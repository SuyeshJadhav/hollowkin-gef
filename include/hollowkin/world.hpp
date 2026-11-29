#pragma once

#include <hollowkin/events.hpp>
#include <hollowkin/hud.hpp>
#include <hollowkin/objects.hpp>
#include <hollowkin/rng.hpp>
#include <hollowkin/rules.hpp>

#include <engine/events/eventManager.hpp>
#include <engine/memory/objectAllocator.hpp>
#include <memory>
#include <optional>
#include <vector>

namespace engine { class KeyboardState; }

namespace engine::events { struct inputEvent; }

namespace hollowkin {
class BattleWorld {
public:
  BattleWorld(Config config, AllocationMode mode, std::uint32_t seed);
  BattleWorld(Config config, AllocationMode mode, std::unique_ptr<DrawSource> draws);
  ~BattleWorld();
  BattleWorld(const BattleWorld &) = delete;
  BattleWorld &operator=(const BattleWorld &) = delete;
  BattleWorld(BattleWorld &&) = delete;
  BattleWorld &operator=(BattleWorld &&) = delete;

  void attachHud(engine::Scene &scene, engine::FontId font, const SpriteSet &sprites = {});
  void attachHud(engine::Scene &scene, HudFonts fonts, const SpriteSet &sprites = {},
                 const UiSet &ui = {});
  void start(engine::Scene &scene, std::int64_t tick);
  void step(engine::Scene &scene, const engine::KeyboardState &now,
            const engine::KeyboardState &prev, std::int64_t tick, float dt);
  bool lockDraft(engine::Scene &scene, std::int64_t tick);
  bool submitMove(int slot, std::int64_t tick);
  bool submitSwitch(int slot, std::int64_t tick);
  const std::vector<std::string> &revealedLog() const { return revealed_; }
  std::vector<std::string> turnLog() const;
  const std::vector<std::string> &battleTranscript() const { return transcript_; }
  PanelState shown(Side side) const { return shown_[static_cast<std::size_t>(side)]; }
  Outcome outcome() const { return outcome_; }
  int drawsConsumed() const { return draws_.count; }
  void requestRestart() { restartPending_ = true; }

  DraftState &draft() { return draft_; }
  const DraftState &draft() const { return draft_; }
  Menu menu() const { return menu_; }
  int cursor() const { return cursor_; }
  bool switchRefused() const { return switchRefused_; }
  int benchSlot(int row) const;
  Phase phase() const { return phase_; }
  int battleId() const { return battleId_; }
  int turnId() const { return turnId_; }
  int active(Side side) const { return active_[static_cast<std::size_t>(side)]; }
  const BattleCombatant *combatant(int slot) const;
  PoolUsage poolUsage() const;
  const engine::memory::objectAllocator<BattleCombatant> &combatantAllocator() const {
    return combatants_;
  }
  engine::events::eventManager &events() { return events_; }

private:
  void refreshHud(engine::Scene &scene) const;
  void openDraft();
  void enterPhase(Phase phase);
  void openMenu(Menu menu);
  void onInput(const engine::events::inputEvent &e, engine::Scene &scene);
  void restartToDraft();
  void releaseCombatants() noexcept;

  class CountedDraws final : public DrawSource {
  public:
    explicit CountedDraws(std::unique_ptr<DrawSource> source);
    int draw(int n) override;
    void restart() override;
    int count = 0;
  private:
    std::unique_ptr<DrawSource> source_;
  };
  bool current(int battle, int turn) const;
  void commit(int choice, bool switching, std::int64_t tick);
  PartyView party(Side side) const;
  PanelState panel(Side side) const;
  void appendLine(std::string text);
  void showLine(const LogLine &line);
  void finishTurn(std::int64_t commitTick);
  void on(const TurnCommitted &e);
  void on(const SwitchExecuted &e);
  void on(const MoveExecuted &e);
  void on(const DamageDealt &e);
  void on(const TurnEnded &e);
  void on(const BattleEnded &e);
  void on(const LogReveal &e);

  std::optional<HudIds> hud_;
  Config config_;
  CountedDraws draws_;
  engine::events::eventManager events_;
  engine::memory::objectAllocator<BattleCombatant> combatants_;
  std::array<BattleCombatant *, kRosterSize> roster_{};
  std::array<int, 2> active_{-1, -1};
  DraftState draft_;
  Phase phase_ = Phase::Draft;
  Phase phaseAtTickStart_ = Phase::Draft;
  Menu menu_ = Menu::Moves;
  int cursor_ = 0;
  bool switchRefused_ = false;
  int battleId_ = 0, turnId_ = 0;
  int playerChoice_ = 0, wardenMove_ = 0;
  bool switching_ = false;
  Outcome outcome_ = Outcome::None;
  Phase nextPhase_ = Phase::Choose;
  std::array<PanelState, 2> shown_{};
  std::vector<LogLine> lines_;
  std::vector<std::string> transcript_, revealed_;
  bool restartPending_ = false;
};
} // namespace hollowkin
