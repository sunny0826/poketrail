# 步行状态归属与验收

玩法、培养账户与遭遇规则见[玩法契约](walking-progression.md)，旧档升级见[迁移契约](save-migration.md)。

## 调用者和状态归属

Engine继续唯一修改Save，复用`stage → submit → retrySave`，UI不拆分进化、扣费和资格更新。以下 Engine 方法声明在[adventure.hpp](../../firmware/apps/20_pokedex/adventure.hpp)，`SpeciesProgress`、`EvolveRequest` 和 `availableBalls` 声明在[adventure_model.hpp](../../firmware/apps/20_pokedex/adventure_model.hpp)：

```cpp
struct SpeciesProgress { uint64_t walked, spent; };
struct EvolveRequest { uint16_t from, to; uint64_t rosterRevision; };
EvolutionView evolutionView(uint16_t species) const;
CommandResult evolve(EvolveRequest, const ClockReading&);
CommandResult giveUpCapture(uint64_t encounterId);
uint64_t availableBalls(const Save&);
```

详情读 `evolutionView(partner)`，得到最多七条目标、费用、阻塞原因及 revision；确认时只提交 `{view.from, target, view.revision}`。Engine复核阶段、边、拥有、额度和合法 ClockReading；`trusted=false` 合法，不强迫校时。TargetOwned、InsufficientProgress、Stale 表示目标冲突、培养不足和过期请求；NoBalls 仅用于规则版本小于 3 的旧在途场。

`rosterRevision` 在首次获得当前资格、切换、进化时递增；纯步数及经已保存在途场捕获当前已拥有、但从未捕获过的赠送伙伴时不变。最后进化回执保存完整请求、费用和 Stamp；相同请求先返回 Duplicate，再检查其他旧 revision 为 Stale。有效进化同一 candidate 扣来源 spent、替换拥有、登记目标、切换携带伙伴并更新回执；当前遭遇的伙伴字段在该场开战时更新为当前携带者，战斗到结果阶段使用同一绑定。更早请求可以返回 Stale，不会再扣费。Released 未确认结果时重复放弃返回 Duplicate，旧场 ID 在下一场返回过期错误且不改变状态。

| 模块 | 责任 |
| --- | --- |
| adventure_model、adventure_progression | 账户、校验、只读进化视图与费用 |
| adventure.cpp／steps／capture | 唯一事务、归步、遭遇、投球次数、旧规则扣球和奖励 |
| motion、runtime | 峰值归属、原日期标签、时间未知门禁、每日上限和用户意图 |
| screens、runtime_input | 只读页面、确认与等待，不直接写存档 |
| 规则 JSON、目录生成器 | 唯一父关系、费用、普通资格与编译期表 |
| save_codec、file_store | 版本解析、CRC、双槽选择和完整回读；不产生游戏奖励 |

Save v2 新增 151 个培养账户、19 字节曾获得位图、rewardBaseSteps、ballsSpent、legacyChargedCount、voidedLegacyCount、rosterRevision、lastEvolution；Encounter 新增 legacyFreeAttempts。Save v3 把物种数组扩到 251：32 字节拥有／曾获得位图、251 个培养账户与捕获次数、251 张首捕卡，新增的 100 项初始为空。Save v4 追加 `encounterTarget`（下一场 200–500 步目标）与 `explorationSpent`（累计已扣探索步），维持 `spent + credit == totalSteps` 账目；新遭遇规则版本为 3（普通 85/92/98、稀有 70/80/90，球不限量），规则版本与存档版本分开处理；schema1/2/3 的旧布局保持可读。Save v5 保留 v4 布局，按属性校验遭遇路线；Save v6 扩为 649 个账户、捕获次数与首捕卡，以及各 82 字节的拥有／曾获得位图。Save v7 保留 v6 布局，`route` 字节改为五个地区（3–7），0–2 的森林、海边、洞窟只保留在历史捕捉记录中；在途遭遇的地区必须等于物种所属地区。Save v8 在 v7 的尾部追加语言字节，旧档默认中文。Save v9 在 v8 尾部追加后续遭遇 FIFO，含当前场最多 32 场，旧档的后续队列初始化为空；当前场保持原快照。Save v10 保持相同内存模型与语义校验，将线格式改为固定前缀（`language` 位于文件偏移 874 字节）+ 变长 `history`／`recent`／`encounterQueue` + 按物种统一稀疏表；schema1–9 保留各自原定长布局继续独立读写。Save v11 保持 v10 稀疏布局，在 `DayBucket` 序列化每日 `encounters`（`language` 偏移 875）；`encounterQueue` 必须为空，活动遭遇不再排队，探索进度可在活动遭遇、每日上限或时间未知时暂停；schema4–10 旧校验保留。

实现入口：[Engine冻结提交与启动迁移](../../firmware/apps/20_pokedex/adventure.cpp)、[各版本语义校验](../../firmware/apps/20_pokedex/adventure_model.cpp)、[计步队列与安全刷步](../../firmware/apps/20_pokedex/adventure_steps.cpp)、[进化事务](../../firmware/apps/20_pokedex/adventure_progression.cpp)、[投球准备与结算](../../firmware/apps/20_pokedex/adventure_capture.cpp)、[捕获练习](../../firmware/apps/20_pokedex/practice_capture.cpp)。新增字段和状态由这些实际调用路径统一处理，页面读取已发布状态。

## 换伙伴前后的步数归属

Detector 在更新 `peakAt_` 时同时冻结本拍 `uint16_t` 不透明归属标签，三个待确认峰分别保存自己的标签。Runtime 每拍传入已发布的 partner；保存未完成期间仍传旧伙伴。确认后把原标签和原 ClockReading 放入 StepEvent，经 Runtime 和 Engine 两层队列传递。`acceptPeak`、`observeSteps` 和刷队时都不重取当前伙伴。

因此两峰 A、切换 B、第三峰 B 的结果是 A/A/B；两次成功切换可得到 A/B/C。进化后迟到的来源峰仍计入来源永久账户，即使该形态当前已不拥有。Engine校验标签为 0 或曾获得物种，保留 bootGeneration+batchId 去重；同一事件不能重复归步或培养。

切换／进化前先按原标签刷已确认队列；刷队保存失败则先重试存档，重新确认意图。操作本身不 reset Detector，不因换伙伴丢掉待确认两峰。现有异常采样、震动抑制和校时清理仍可能丢弃未确认峰，继续显示质量缺口。队列满、掉电前未保存步数不承诺恢复。标签机制已接入真实Detector、Runtime和Engine；主机合成波形覆盖A/A/B、A/B/C、进化后迟到峰及保存失败期间的旧伙伴归属。这些结果不证明设备步数准确。

## 资源与验收

schema1–9 使用各自定长字段布局，历史编码宽度保持不变：schema6 将单槽缓冲上限增到 49,152 字节，schema7–8 沿用，schema9 将上限增到 51,200 字节以容纳 31 个后续遭遇快照。schema10 在保留 `maxEncodedSize = 51,200` 字节上限的前提下，改为固定前缀 + 变长历史/近期/队列 + 按物种统一稀疏表（空档 880 字节、649 全捕 49,325 字节、含满 31 排队遭遇 48,810 字节）。schema11 沿用同一稀疏布局并在今日／每日历史各加 1 字节每日遭遇次数（空档 881 字节，最大仍受 51,200 上限保护）。`FileStore::Workspace` 包含两槽编码缓冲、同次提交的候选字节、解码状态以及用于跳过已同步正常提交预读的 `synced`／`currentSlot`／`currentSequence` 状态缓存（写后完整回读校验与失败全盘扫描恢复不变；阶段三后台异步提交待实机测量后再评估）。649 个永久账户也扩大了 Engine 的已发布与候选 Save。实际编码长度与结构大小由 `test-adventure`、`test-storage` 的本轮输出确认；目标资源占用以本轮构建为准，证据边界见[验证说明](../verification.md)。

C152 的 Runtime、存储工作区和测试模式大缓冲使用 PSRAM，分配失败返回错误，不回退挤占内部 RAM，也不通过格式化解决。Runtime 重建先释放旧实例，避免测试模式切换时同时持有两套画面和 Engine。主机使用普通堆，并通过 ESP32 分配接口替身检查能力位和失败后不写槽；这不证明设备的 PSRAM 峰值或完整任务栈水位。

固件 Flash 和静态 RAM 占用以当前构建输出为准；主机 ABI 不能代替 Xtensa 目标大小。`check-startup-stack` 检查 Engine 启动局部栈帧，不能代替完整任务栈或全系统堆峰值测量。

| 验证入口 | 必须观察到的行为 |
| --- | --- |
| 规则生成器和素材检查 | 320 条边，保留旧 122 条费用；649 种都有获取归属，旧 124 种普通资格保留；五个地区按固定图鉴推导编号范围且各有普通种，旧档路线按属性推导，传说／幻兽保留，地区形态排除；schema1–4 旧掩码逐值一致；动画缩放读显式 [sprite-scales.json](../../assets/sprite-scales.json)，新增宝宝关系不改变既有画面 |
| Engine真实计步入口 | 目标-1/目标、1000、10000、15000；跨日、活动遭遇、每日上限、unknown和重放无丢余数或重复收益；目标 1–5000 均匀随机；schema11 账目满足暂停/清队列后的上下界 |
| 320 条边逐边门槛 | 费用−1拒绝，费用及费用+1正确替换；永久历史、赠送伙伴经已保存在途场唯一捕获时复用余额、目标冲突、伊布七分支、无畏小子三分支、土居忍士两分支和旧迷你龙培养 |
| Detector → Runtime → Engine | 两旧峰后切换、两次切换、进化后迟到峰、保存失败；归属和日期不漂移；异常缺口仍可见 |
| 实际页面与Button_Class | 649 种全部拥有分页、携带标记、七分支分页和确认释放门；胜利等待可留首页、采样和返回同场；649 图鉴循环、长名称和末页返回；球图标旁显示捕获种数，遭遇计数与“继续遭遇1”菜单一致；今日达上限横幅与暂停进度条不误导；时间未知只显示日期页两个入口 |
| 实际投球时间线 | 准备零占用、按下/超时计一次、重复键零占用、成功不能再投、Released与Escaped分开；无限球不再返回NoBalls |
| 捕获练习 | 随机物种、真实对战与两次投球判定，独立对象不读写存档、不写图鉴 |
| codec与双槽故障注入 | schema1–9 历史布局与字节样本、schema10 固定前缀/变长队列/稀疏表编码（含空档压缩与 649 满图鉴/32 队列边界体积）、schema11 每日遭遇计数与 10→11 清队列/零活动余额迁移、9→10 无损升级、非法稀疏掩码/乱序重复物种 ID/截断与尾字节拒绝、8→9 单场保留、历史队列容量／顺序／重复物种／未投球约束与 schema11 空队列校验、地区字节校验、旧版高 ID／非空尾部／位图填充拒绝、schema3 活动尾部、v4 账目与 v5 路线升级、v5 在途场迁移及高 ID 历史掩码边界、6→7 三种在途阶段改到所属地区且历史路线保留、槽位缓存跳过预读与故障回退扫描、混合槽和失败重试、同序冲突、未知版本、旧首捕和免费前缀保留 |
| 真实提交失败和重启 | 写前、部分写、写后回读失败；完整旧或新快照，重试无双扣/双进化；升级后再次启动保留账目 |
| 溢出与资源 | 总步/培养/花费/ID/revision上界、历史 128队列满、实际编码长度、全部Save副本峰值RAM、完整栈 |
| 设备验收 | 四种携带误差、采样/输入/Flash时延、RTC保持与恢复、电流、满盘/物理掉电、挂载保留和初始化 |

自动检查与设备待验范围统一维护在[验证说明](../verification.md)。主机合成波形、故障注入与截图不代表实体计步、屏幕效果、RTC 保持或断电恢复已经通过。
