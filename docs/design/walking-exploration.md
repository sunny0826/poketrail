# 总步、球和探索

[返回步行培养与存档契约](walking-progression.md#总步球和探索)。

规则 3 的球不限量，每场最多投两次，不检查库存，也不增加 `ballsSpent`。旧存档的 `rewardBaseSteps`／`ballsSpent` 保留并可校验；仅仍保留 `ruleVersion < 3` 的在途场按旧规则检查和扣球，规则 2 的当前场会在升级 schema4 时切换为规则 3，再随同一次启动升级到当前 schema11。相对 `rewardBaseSteps` 每累计 1000 总步仍触发保存；在规则 3 下只用于保存节奏，不发球。

探索账目：当前规则每场遭遇在 **1–5000** 之间均匀随机抽取目标步数并持久化在 `encounterTarget`；每天最多遭遇 **2 次**，计数保存在 `DayBucket::encounters`，跨日归档后新 `today` 自动归零。已有活动遭遇（`phase != Walking`）时不再生成新遭遇，也不排队；当前场确认结果后回到 Walking，不自动补位。触发遭遇时 `explorationSpent += encounterTarget`、`explorationCredit = 0`、`today.encounters++`，并立即抽取下一场随机目标；同一批多步跨过目标后的剩余步数不会留在余额中，结束当前遭遇或进入次日后从 0 重新累计。已有活动遭遇、今日已达上限或时间未知时暂停探索进度：`explorationCredit` 不递增；时间已知时 `totalSteps`、`today.steps` 与携带者 `progress[partner-1].walked` 仍照常增加。地区候选耗尽或条件不满足时不建场、不扣探索步；切换地区时若条件满足可用已有余额建场。

当前 schema11 的账目校验允许暂停与迁移清队列带来的未花步数：`encounterTarget` 在 `[1, 5000]`，`explorationSpent <= totalSteps`，`explorationCredit <= totalSteps - explorationSpent`，`explorationSpent >= legacyChargedCount * 500`，且 `modernSpent = explorationSpent - legacyChargedCount * 500 >= modern`。历史 schema4–10 继续按原 200–500 目标与严格账式校验，见[迁移契约](save-migration.md#schema10-迁移到-schema11)。累计扣步校验仍兼容迁移前按 5000 步消费的历史场次。午夜、时区变化、进化和换伙伴均不重置当前余额或目标；跨日只重置每日遭遇次数。

已选 starter、处于 Walking、时间已知（`clockKnown`）、今日遭遇次数未达 2、目标在范围内、探索余额至少达到目标且仍有候选物种时建场，扣目标步数并保存物种、伙伴、地区、seed 和 ID，随后为下一场抽取新目标；活动场与候选物种不重复。`encounterQueue` 在当前 schema11 必须为空且槽位全空；旧 schema9–10 队列在升级时清空并只保留当前场。保存失败冻结整批候选与顺序，重试成功前显示旧计数；重复结果确认必须核对当前 ID，不得重复扣步或重抽。

时间未知时 `Runtime::sample` 不提交计步事件，`Engine::applyStep`／`createEncounter` 在无有效日期（`!dated`／`!clockKnown`）时绝不推进 `explorationCredit` 或创建遭遇；时间已知但日期异常或待确认校时的直接事件同样只累计总步／未知日期，不推进探索余额。时间未知门禁与校时恢复见[时钟恢复](clock-recovery.md)。

瞄准态只要求本场还有次数；首次按住才开启 RAM 时间线并把目标时刻定为按住时刻加 1500ms。投出或超时 Miss 占用一次机会，同笔保存已用次数、AttemptKey、判档、概率、roll、捕获与结果，成功不能再第二投。规则版本 3 起概率为普通 85/92/98、稀有 70/80/90、Miss=0；规则版本 1–2 的在途遭遇继续按旧表结算。窗口开启后未结算就重启不占用次数；已经写入的同一尝试不再抽签或发奖励。按住不足 250ms 的误触视为未投出：关闭窗口且不占用次数。判定窗口仍为 Perfect ±70ms、Nice ±120ms、Normal ±180ms。

每跨过一个 1000 步保存触发点，或培养账户可用量达到某条出边费用，都要求在安全时机提交；进化资格只在提交成功后开放。战斗或投球时间线中先排队，在结束或现有安全间隙归账。重启后的今日恢复与回拨边界见[时钟恢复](clock-recovery.md)。
