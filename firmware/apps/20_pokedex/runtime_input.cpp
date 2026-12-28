#include "runtime.hpp"
#include "menu_layout.hpp"
#include "viewer_screen.hpp"
#include <cstdlib>
namespace pokedex { namespace ui {
using namespace adventure;
namespace {
bool recordPage(Page page) {
  return page == Page::FirstCaptures || page == Page::Recent || page == Page::Days || page == Page::Achievements;
}
unsigned recordTile(Page page) {
  return page == Page::FirstCaptures ? 0 : page == Page::Recent ? 1 : page == Page::Days ? 2 : 3;
}
bool allowMenuRepeat(const ScreenState& s, const Engine& e) {
  return (s.page == Page::Clock && s.editing) ||
         (s.page == Page::Partners && menuCount(s, e) > menu_layout::kPageSize) ||
         recordPage(s.page);
}
void setPressed(ScreenState& screen, bool& dirty, int16_t index, PressedAux aux) {
  if (screen.pressedIndex == index && screen.pressedAux == aux) return;
  screen.pressedIndex = index;
  screen.pressedAux = aux;
  dirty = true;
}
void clearTouchPress(ScreenState& screen, bool& dirty) {
  screen.touchPress = ScreenState::TouchPress();
  screen.touchPress.page = screen.page;
  setPressed(screen, dirty, -1, PressedAux::None);
}
void updateTouchPress(ScreenState& screen, const Engine& engine, bool& dirty, Input& input) {
  auto& tp = screen.touchPress;
  if (tp.page != screen.page) clearTouchPress(screen, dirty);
  if (screen.page == Page::Battle || screen.page == Page::Practice ||
      screen.page == Page::Throw || screen.page == Page::PracticeThrow) {
    clearTouchPress(screen, dirty);
    return;
  }
  const TouchHit hit = screen.page == Page::Viewer
      ? (input.y < 80 ? TouchHit{-2, PressedAux::None}
                      : viewer_screen::kEvolutionPreviewButton.contains(input.x, input.y)
                            ? TouchHit{1, PressedAux::None}
                            : TouchHit{-1, PressedAux::None})
      : touchHit(screen, engine, input.x, input.y);
  if (input.touch && input.touchDown) {
    tp.active = true;
    tp.invalidated = false;
    tp.page = screen.page;
    tp.startX = int16_t(input.x);
    tp.startY = int16_t(input.y);
    tp.startIndex = hit.index;
    tp.startAux = hit.aux;
  }
  const bool valid = tp.active && !tp.invalidated &&
                     std::abs(input.x - tp.startX) <= viewer::kTouchClickTolerancePx &&
                     std::abs(input.y - tp.startY) <= viewer::kTouchClickTolerancePx &&
                     hit.index == tp.startIndex && hit.aux == tp.startAux;
  if (input.touchDown) {
    if (tp.active && !valid) tp.invalidated = true;
    const bool show = valid && !input.leftDown && !input.rightDown && screen.page != Page::Viewer;
    setPressed(screen, dirty, show ? tp.startIndex : int16_t(-1),
               show ? tp.startAux : PressedAux::None);
    return;
  }
  const bool suppress = tp.active && !valid;
  clearTouchPress(screen, dirty);
  if (suppress) input.click = input.back = false;
}
}
bool Runtime::handleTestHold(const Input& input) {
  const bool entryPage = screen_.page == Page::Settings || screen_.page == Page::Error ||
                         screen_.page == Page::DateWelcome;
  if (!entryPage) { testHoldActive_ = false; return false; }
  const bool inTitle = input.x >= 40 && input.x <= 426 && input.y < 80 &&
                       !input.leftDown && !input.rightDown;
  if (input.held && inTitle) {
    if (!testHoldActive_) { testHoldActive_ = true; testHoldStarted_ = input.at; }
    return true;
  }
  if (!testHoldActive_) return false;
  if (input.held) { testHoldActive_ = false; return false; }
  const bool longEnough = input.at - testHoldStarted_ >= 2000;
  testHoldActive_ = false;
  if (longEnough) {
    clearTouchPress(screen_, dirty_);
    testEntryReturn_ = screen_.page;
    navigate(screen_.testMode ? Page::TestHub : Page::TestEntry);
    return true;
  }
  return false;
}
void Runtime::goBack() {
  if (screen_.page == Page::Language) leaveLanguage();
  else if (screen_.page == Page::TestEntry) navigate(testEntryReturn_);
  else if (screen_.page == Page::TestHub) navigate(screen_.testMode ? Page::Home : Page::Settings);
  else if (screen_.page == Page::TestSteps || screen_.page == Page::TestScenarios ||
           screen_.page == Page::TestFaults || screen_.page == Page::TestDiagnostics ||
           screen_.page == Page::TestExit) navigate(Page::TestHub);
  else if (screen_.page == Page::PracticeThrow || screen_.page == Page::PracticeResult) endPractice();
  else if (screen_.page == Page::Viewer) {
    openMenu(MenuItem::Pokedex); syncPage();
  } else if (screen_.page == Page::Settings) openMenu(MenuItem::Settings);
  else if (screen_.page == Page::Records) openMenu(MenuItem::Records);
  else if (recordPage(screen_.page)) {
    recordFirstCapturesSelection();
    const unsigned tile = recordTile(screen_.page);
    navigate(Page::Records); screen_.selected = tile;
  } else if (screen_.page == Page::Clock)
    navigate(clockKnown(engine_.view())
                 ? (engine_.view().starter ? Page::Settings : Page::DateWelcome)
                 : Page::DateWelcome);
  else if (screen_.page == Page::EvolutionPreviewTargets) navigate(Page::Viewer);
  else if (screen_.page == Page::EvolutionConfirm) leaveEvolutionConfirm();
  else if (screen_.page == Page::PartnerDetail) returnToPartners();
  else if (screen_.page == Page::CarriedPartner) {
    partnersFromCarried_ = false;
    openMenu(MenuItem::Partner);
  } else if (screen_.page == Page::Partners && partnersFromCarried_) openCarriedPartner();
  else if (screen_.page == Page::Partners) openMenu(MenuItem::Partner);
  else if (screen_.page == Page::Routes) routesReturn_ == Page::Home ? navigate(Page::Home) : openMenu(MenuItem::Region);
  else if (screen_.page == Page::Result) acknowledgeResult(false);
  else navigate(Page::Home);
}
void Runtime::handle(const Input& raw) {
  if (screen_.touchPress.page != screen_.page) clearTouchPress(screen_, dirty_);
  if (screen_.page == Page::Evolution || screen_.page == Page::EvolutionPreview) {
    if (raw.left || raw.right || raw.click) {
      skipEvolution(screen_.evolutionAnim, raw.at);
      dirty_ = true;
      waitForRelease();
    }
    return;
  }
  Input input = raw;
  updateTouchPress(screen_, engine_, dirty_, input);
  if (handleTestHold(raw)) return;
  if (engine_.ready() && !engine_.savePending() && !clockKnown(engine_.view()) &&
      screen_.page != Page::DateWelcome && screen_.page != Page::Clock &&
      screen_.page != Page::Language && !isTestPage(screen_.page)) return;
  if (screen_.page == Page::Home) {
    const PressedAux aux = touchHit(screen_, engine_, input.x, input.y).aux;
    if (aux != PressedAux::None && (input.click || input.touch)) {
      if (input.click) { clearTouchPress(screen_, dirty_); activateHomeShortcut(aux); }
      return;
    }
    if (input.back && !input.touch) { waitForRelease(); return; }
    if (input.touch || input.leftDown || input.rightDown || input.left || input.right) {
      clearTouchPress(screen_, dirty_);
      openMenu(MenuItem::Encounter);
    }
    return;
  }
  const bool immediate = screen_.page == Page::Viewer || screen_.page == Page::Battle ||
                         screen_.page == Page::Practice || screen_.page == Page::Throw ||
                         screen_.page == Page::PracticeThrow;
  if (!immediate) {
    if (input.touch || input.click || input.swipe) {
      menuButtons_.consume();
      input.left = input.right = false;
    } else {
      const auto action = menuButtons_.update(input.leftDown, input.rightDown,
                                              input.at, allowMenuRepeat(screen_, engine_));
      input.left = action == MenuAction::Previous || action == MenuAction::Confirm;
      input.right = action == MenuAction::Next || action == MenuAction::Confirm;
    }
  }
  const bool throwRelease = !input.touchDown && !input.rightDown &&
    ((screen_.page == Page::Throw && screen_.charging && engine_.throwView().active) ||
     (screen_.page == Page::PracticeThrow && screen_.charging && practiceCapture_.throwView().active));
  if (!input.any() || throwRelease) {
    if (!throwRelease) return;
    screen_.charging = false;
    const bool shortHold = input.at - screen_.chargeStartMs < kThrowMinHoldMs;
    if (shortHold) {
      screen_.throwCancelNoticeActive = true;
      screen_.throwCancelNoticeUntilMs = input.at + 600u;
    } else {
      screen_.throwCancelNoticeActive = false;
    }
    if (screen_.page == Page::Throw) {
      const auto key = engine_.throwView().key;
      if (shortHold) { engine_.cancelThrow(key); dirty_ = true; return; }
      if (!dimmed() && graphicsReady_) {
        screen_.throwCommitting = true;
        const uint32_t renderStart = platform_.now();
        if (!screens_.draw(screen_, engine_, practiceCapture_.battleView(), input.at))
          ++metrics_.displayErrors;
        lastRender_ = platform_.now();
        metrics_.maxRenderMs = std::max(metrics_.maxRenderMs, lastRender_ - renderStart);
      }
      const auto result = engine_.pressThrow(key, input.at, readingAt(input.at));
      screen_.throwCommitting = false;
      if (result == CommandResult::Applied) {
        const auto& a = engine_.view().encounter.attempts[key.attemptIndex - 1];
        CaptureAnim anim;
        anim.active = true;
        anim.startMs = platform_.now();
        anim.timing = a.timing;
        anim.captured = a.captured;
        anim.wiggleBreak = a.captured ? 0 : uint8_t(1 + a.roll % 3);
        screen_.capture = anim;
        lastCaptureCue_ = 0;
        lastCheckpoint_ = anim.startMs;
        feedback(a.timing == Timing::Perfect ? 40 : 20);
      } else {
        screen_.command = result;
      }
      dirty_ = true;
    } else {
      if (shortHold) { practiceCapture_.cancelThrow(); dirty_ = true; return; }
      const auto outcome = practiceCapture_.pressThrow(input.at);
      if (outcome.valid) startPracticeCapture(outcome);
      dirty_ = true;
    }
    return;
  }
  dirty_ = true;
  if (screen_.page == Page::Viewer) {
    if (input.back) goBack();
    else if (input.click && !input.left && !input.right &&
             viewer_screen::kEvolutionPreviewButton.contains(input.x, input.y))
      openEvolutionPreview(viewer_screen::species());
    return;
  }
  if (screen_.page == Page::Battle || screen_.page == Page::Practice) {
    const bool practice = screen_.page == Page::Practice;
    if (input.pause || (input.touch && input.y < 85)) {
      if (practice) practiceCapture_.requestPause(); else engine_.requestPause();
      return;
    }
    bool left = input.left || (input.touch && input.x < 233);
    bool right = input.right || (input.touch && input.x >= 233);
    if (left || right) {
      Action action = left && right ? Action::Both : left ? Action::Dodge : Action::Attack;
      if (practice) practiceCapture_.press(action, input.at); else engine_.press(action, input.at);
    }
    return;
  }
  if (screen_.page == Page::Throw) { handleThrow(input); return; }
  if (screen_.page == Page::PracticeThrow) {
    if (input.back && !screen_.charging) { endPractice(); return; }
    handlePracticeThrow(input);
    return;
  }
  if (input.back && touchBackEnabled(screen_.page)) { goBack(); return; }
  if (!input.left && !input.right && !input.click && !input.swipe) return;
  bool confirm = input.left && input.right;
  if (screen_.page == Page::Clock && screen_.editing) {
    if (confirm || (input.click && input.y >= 365)) screen_.editing = false;
    else if (input.left || input.right || input.click)
      editClock(input.left || (input.click && input.x < 233) ? -1 : 1);
    return;
  }
  const unsigned count = menuCount(screen_, engine_);
  if (!count) return;
  if (screen_.selected >= count) screen_.selected = 0;
  const bool record = recordPage(screen_.page);
  if (record && input.swipe) {
    screen_.selected = (screen_.selected + count + input.swipe) % count;
    recordFirstCapturesSelection();
    return;
  }
  if (record && input.click) {
    if (input.y >= 340) { goBack(); return; }
    if (screen_.page == Page::FirstCaptures && input.y >= 80 && input.y <= 104 &&
        input.x >= 120 && input.x <= 346) {
      jumpFirstCapturesGeneration();
      return;
    }
    if (input.y >= 80) {
      screen_.selected = (screen_.selected + (input.x < 233 ? count - 1 : 1)) % count;
      recordFirstCapturesSelection();
    }
    return;
  }
  const menu_layout::Hub* hub = hubFor(screen_.page);
  if (input.swipe) {
    if (!hub && count > menu_layout::kPageSize)
      screen_.selected = input.swipe > 0 ? menu_layout::nextPage(screen_.selected, count)
                                         : menu_layout::previousPage(screen_.selected, count);
    return;
  }
  if (input.click) {
    const int row = hub ? menu_layout::hubAt(*hub, input.x, input.y)
                        : menu_layout::rowAt(input.x, input.y, menuTop(screen_, engine_));
    if (row >= 0) {
      const unsigned selected = hub ? unsigned(row) : menu_layout::first(screen_.selected) + unsigned(row);
      if (selected < count && menuSelectable(screen_, engine_, selected)) { screen_.selected = selected; confirm = true; }
    } else if (!hub && count > menu_layout::kPageSize) {
      if (menu_layout::kPreviousPage.contains(input.x, input.y))
        screen_.selected = menu_layout::previousPage(screen_.selected, count);
      else if (menu_layout::kNextPage.contains(input.x, input.y))
        screen_.selected = menu_layout::nextPage(screen_.selected, count);
    }
  } else if (!confirm) {
    for (unsigned i = 0; i < count; ++i) {
      screen_.selected = (screen_.selected + (input.left ? count - 1 : 1)) % count;
      if (menuSelectable(screen_, engine_, screen_.selected)) break;
    }
    recordFirstCapturesSelection();
  }
  if (confirm && menuSelectable(screen_, engine_, screen_.selected)) activate(screen_.selected, input.at);
}
void Runtime::activateTest(unsigned item) {
  switch (screen_.page) {
    case Page::TestEntry:
      if (item == 2) goBack();
      else if (item == 0) testRequest_ = screen_.testMode ? TestRequest::ResetSnapshot : TestRequest::EnterSnapshot;
      else if (item == 1) testRequest_ = screen_.testMode ? TestRequest::ResetBlank : TestRequest::EnterBlank;
      break;
    case Page::TestHub:
      if (item == 0) navigate(Page::TestSteps);
      else if (item == 1) openClock();
      else if (item == 2) navigate(Page::TestScenarios);
      else if (item == 3) navigate(Page::TestFaults);
      else if (item == 4) navigate(Page::TestDiagnostics);
      else if (item == 5) { testEntryReturn_ = Page::TestHub; navigate(Page::TestEntry); }
      else if (item == 6) navigate(Page::TestExit);
      else navigate(Page::Home);
      break;
    case Page::TestSteps: {
      static const unsigned counts[] = {1, 10, 100, 1000, 5000};
      if (item < 5 && injectSteps(counts[item])) navigate(Page::TestHub);
      else if (item < 5) screen_.testFailure = true;
      else goBack();
      break;
    }
    case Page::TestScenarios:
      if (item == 0) testRequest_ = TestRequest::ScenarioAccount;
      else if (item == 1) testRequest_ = TestRequest::ScenarioNearEncounter;
      else if (item == 2) testRequest_ = TestRequest::ScenarioCurrentThrow;
      else if (item == 3) testRequest_ = TestRequest::ScenarioLegacy;
      else goBack();
      break;
    case Page::TestFaults:
      if (item < 4) {
        if (testHost_) {
          testHost_->setFault(TestFault(item));
          screen_.testFailure = false;
        }
      } else goBack();
      break;
    case Page::TestExit:
      if (item == 0) testRequest_ = TestRequest::Exit;
      else goBack();
      break;
    default: break;
  }
}
void Runtime::activate(unsigned item, uint32_t at) {
  const auto& v = engine_.view();
  switch (screen_.page) {
    case Page::Language: activateLanguage(item); break;
    case Page::TestEntry: case Page::TestHub: case Page::TestSteps: case Page::TestScenarios:
    case Page::TestFaults: case Page::TestDiagnostics: case Page::TestExit:
      activateTest(item); break;
    case Page::Error:
      if (item == 1) navigate(Page::Viewer);
      else if (item == 2) openLanguage();
      else {
        if (engine_.savePending()) engine_.retrySave(); else engine_.begin();
        syncTestMode();
        if (!engine_.savePending() && engine_.ready()) {
          batchId_ = v.lastStepBatch > batchId_ ? v.lastStepBatch : batchId_;
          if (pendingClockWrite_) continueClockWrite();
          else if (pendingRoster_ != PendingRoster::None) resumeSavedProgression();
          else navigate(Page::Home);
        }
      }
      break;
    case Page::DateWelcome:
      if (item == 0) openClock();
      else if (item == 1) openLanguage();
      break;
    case Page::Starter:
      if (item == 3) navigate(Page::DateWelcome);
      else { const uint16_t ids[] = {1,4,7}; engine_.chooseStarter(ids[item]); navigate(Page::Home); }
      break;
    case Page::Menu:
      switch (MenuItem(item)) {
        case MenuItem::Encounter:
          if (v.phase == Phase::EncounterReady) navigate(Page::Encounter);
          else if (v.phase == Phase::ThrowReady) navigate(Page::Throw);
          break;
        case MenuItem::Region: routesReturn_ = Page::Menu; navigate(Page::Routes); break;
        case MenuItem::Partner: openCarriedPartner(); break;
        case MenuItem::Pokedex: navigate(Page::Viewer); break;
        case MenuItem::Records: navigate(Page::Records); break;
        case MenuItem::Practice: beginPractice(at); break;
        case MenuItem::Settings: navigate(Page::Settings); break;
        case MenuItem::Explore: navigate(Page::Home); break;
      }
      break;
    case Page::Settings:
      if (item == 0) openClock();
      else if (item == 1) openLanguage();
      else goBack();
      break;
    case Page::Routes:
      if (item < kRegionCount) { engine_.selectRoute(regionAt(uint8_t(item))); navigate(Page::Home); }
      else goBack();
      break;
    case Page::Partners: {
      unsigned row = 0;
      for (unsigned id = 1; id <= kSpeciesCount; ++id) if (owns(v, id)) {
        if (row++ == item) { openPartner(id); return; }
      }
      goBack(); break;
    }
    case Page::CarriedPartner: case Page::PartnerDetail: case Page::EvolutionConfirm:
      activateProgression(item, at); break;
    case Page::EvolutionPreviewTargets: chooseEvolutionPreview(item); break;
    case Page::Encounter:
      if (item == 0) { engine_.startBattle(at); navigate(Page::Battle); }
      else if (item == 1) beginPractice(at);
      else if (item == 2) { partnersFromCarried_ = false; navigate(Page::Partners); }
      else navigate(Page::Home);
      break;
    case Page::Pause:
      if (screen_.practice) {
        if (item == 0) { practiceCapture_.resume(at); navigate(Page::Practice); }
        else endPractice();
      } else if (item == 0) { engine_.resume(at); navigate(Page::Battle); }
      else engine_.retreat();
      break;
    case Page::PracticeResult:
      if (item == 0) beginPractice(at); else endPractice();
      break;
    case Page::Result:
      acknowledgeResult(true); break;
    case Page::Records: {
      if (item == 4) { goBack(); break; }
      if (item == 0) { openFirstCaptures(); break; }
      const Page pages[] = {Page::FirstCaptures, Page::Recent, Page::Days, Page::Achievements};
      navigate(pages[item]); break;
    }
    case Page::FirstCaptures: case Page::Recent: case Page::Days: case Page::Achievements:
      if (item + 1 == menuCount(screen_, engine_)) goBack();
      break;
    case Page::Clock:
      if (item < 7) screen_.editing = true;
      else if (item == 7) saveClock(at);
      else goBack();
      break;
    default: break;
  }
}
} }
