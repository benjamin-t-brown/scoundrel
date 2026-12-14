#include "Render.h"
#include "game/calculations.hpp"
#include "game/state.h"
#include "game/utils/cardanim.hpp"
#include "game/utils/transform.hpp"
#include "lib/sdl2w/Draw.h"
#include "lib/sdl2w/L10n.h"
#include "lib/sdl2w/Store.h"
#include "lib/sdl2w/Window.h"
#include <sstream>

namespace program {

double Render::cardScale = 3.;

namespace {
void drawSpriteHelper(sdl2w::Window& window,
                      const std::string& name,
                      double x,
                      double y,
                      bool centered,
                      double angleDeg,
                      double scale) {
  auto& d = window.getDraw();
  const auto& sp = window.getStore().getSprite(name);
  if (angleDeg != 0.0) {
    d.drawSprite(sp,
                 sdl2w::RenderableParamsEx{
                     .scale = {scale, scale},
                     .angleDeg = angleDeg,
                     .x = static_cast<int>(x),
                     .y = static_cast<int>(y),
                     .centered = centered,
                 });
  } else {
    d.drawSprite(sp,
                 sdl2w::RenderableParams{
                     .scale = {scale, scale},
                     .x = static_cast<int>(x),
                     .y = static_cast<int>(y),
                     .centered = centered,
                 });
  }
}

void drawTextHelper(sdl2w::Window& window,
                    const std::string& text,
                    int x,
                    int y,
                    sdl2w::TextSize size,
                    const SDL_Color& color,
                    bool centered) {
  SDL_Color c = color;
  if (c.a == 0) {
    c.a = 255;
  }
  window.getDraw().drawText(text,
                            {
                                .fontName = "default",
                                .fontSize = size,
                                .x = x,
                                .y = y,
                                .color = c,
                                .centered = centered,
                            });
}
} // namespace

Render::Render(sdl2w::Window& windowA) : window(windowA) {}

int Render::cardValueToSpriteIndex(int value) { return 14 - value; }

std::string Render::cardSuitToName(Suit suit) {
  switch (suit) {
  case HEARTS:
    return "hearts";
  case DIAMONDS:
    return "diamonds";
  case SPADES:
    return "spades";
  case CLUBS:
  default:
    return "clubs";
  }
}

void Render::renderCard(const VisualCard& vCard) {
  std::stringstream ss;
  if (vCard.faceDown) {
    ss << "cards_back_0";
  } else {
    ss << "cards_" << cardSuitToName(vCard.card.suit) << "_"
       << cardValueToSpriteIndex(vCard.card.value);
  }

  double scale = cardScale * cardanim::getAnimScale(vCard.anim);
  double rotation = cardanim::getAnimRotation(vCard.anim);
  double offsetX = cardanim::getAnimOffsetX(vCard.anim);
  double offsetY = cardanim::getAnimOffsetY(vCard.anim);
  drawSpriteHelper(window,
                   ss.str(),
                   vCard.pos.x + CARD_WIDTH * cardScale / 2 + offsetX,
                   vCard.pos.y + CARD_HEIGHT * cardScale / 2 + offsetY,
                   true,
                   rotation,
                   scale);
}

void Render::renderWeaponCard(const VisualCard& vCard,
                              std::vector<VisualCard>& weaponDefeated) {
  renderCard(vCard);

  if (vCard.anim.type != cardanim::CardAnim::NONE || vCard.pos.isMoving) {
    return;
  }

  int effectiveValue =
      std::max(0, calcWeaponAttackableValue(vCard, weaponDefeated));
  if (effectiveValue < 15) {
    drawTextHelper(window,
                   "(" + std::to_string(effectiveValue) + ")",
                   static_cast<int>(vCard.pos.x) +
                       (vCard.card.value >= 10 ? 44 : 28),
                   static_cast<int>(vCard.pos.y),
                   sdl2w::TEXT_SIZE_22,
                   {0, 0, 0, 255},
                   false);
  }
}

void Render::renderCursor(const Cursor& cursor) {
  if (cursor.type == CARD) {
    drawSpriteHelper(window,
                     "ui_card_selected_0",
                     cursor.pos.x + CARD_WIDTH * cardScale / 2,
                     cursor.pos.y + CARD_HEIGHT * cardScale / 2,
                     true,
                     0,
                     cardScale);
  } else {
    drawSpriteHelper(window,
                     "ui_button_selected_0",
                     cursor.pos.x,
                     cursor.pos.y,
                     true,
                     0,
                     cardScale);
  }
}

void Render::renderConfirm(const ConfirmData& confirmData, int cursorInd) {
  auto [rw, rh] = window.getDraw().getRenderSize();
  const std::pair<int, int> textPos = {
      rw / 2, rh / 2 - CARD_HEIGHT * CARD_SCALE / 2 + 8};

  drawTextHelper(window,
                 confirmData.text,
                 textPos.first,
                 textPos.second,
                 sdl2w::TEXT_SIZE_22,
                 {255, 255, 255, 255},
                 true);

  if (cursorInd == 0) {
    if (!confirmData.leftHelpText.empty()) {
      drawTextHelper(window,
                     confirmData.leftHelpText,
                     textPos.first,
                     textPos.second + 18,
                     sdl2w::TEXT_SIZE_18,
                     {200, 200, 200, 255},
                     true);
    }
  } else if (cursorInd == 1) {
    if (!confirmData.rightHelpText.empty()) {
      drawTextHelper(window,
                     confirmData.rightHelpText,
                     textPos.first,
                     textPos.second + 18,
                     sdl2w::TEXT_SIZE_18,
                     {200, 200, 200, 255},
                     true);
    }
  }

  if (confirmData.type == PICK_WEAPON_TO_ATTACK_WITH) {
    drawSpriteHelper(window,
                     "ui_card_button_0",
                     CONFIRM_CARD_LEFT_POS.first,
                     CONFIRM_CARD_LEFT_POS.second,
                     true,
                     0,
                     CARD_SCALE);
    if (confirmData.leftDisabled) {
      drawSpriteHelper(window,
                       "card_disabled_0",
                       CONFIRM_CARD_LEFT_POS.first,
                       CONFIRM_CARD_LEFT_POS.second,
                       true,
                       0,
                       CARD_SCALE);
    }

    drawSpriteHelper(window,
                     "ui_card_button_0",
                     CONFIRM_CARD_RIGHT_POS.first,
                     CONFIRM_CARD_RIGHT_POS.second,
                     true,
                     0,
                     CARD_SCALE);

    // HACK manually assume the fist card here
    drawSpriteHelper(window,
                     "card_fist_0",
                     CONFIRM_CARD_RIGHT_POS.first,
                     CONFIRM_CARD_RIGHT_POS.second,
                     true,
                     0,
                     CARD_SCALE);

    drawSpriteHelper(window,
                     "ui_button_0",
                     CONFIRM_BACK_POS.first,
                     CONFIRM_BACK_POS.second,
                     true,
                     0,
                     CARD_SCALE);
    drawTextHelper(window,
                   TRANSLATE("Back"),
                   CONFIRM_BACK_POS.first,
                   CONFIRM_BACK_POS.second,
                   sdl2w::TEXT_SIZE_22,
                   {255, 255, 255, 255},
                   true);
  } else {
    drawSpriteHelper(window,
                     "ui_button_0",
                     CONFIRM_LEFT_POS.first,
                     CONFIRM_LEFT_POS.second,
                     true,
                     0,
                     CARD_SCALE);
    drawTextHelper(window,
                   TRANSLATE("Yes"),
                   CONFIRM_LEFT_POS.first,
                   CONFIRM_LEFT_POS.second,
                   sdl2w::TEXT_SIZE_22,
                   {255, 255, 255, 255},
                   true);
    drawSpriteHelper(window,
                     "ui_button_0",
                     CONFIRM_RIGHT_POS.first,
                     CONFIRM_RIGHT_POS.second,
                     true,
                     0,
                     CARD_SCALE);
    drawTextHelper(window,
                   TRANSLATE("No"),
                   CONFIRM_RIGHT_POS.first,
                   CONFIRM_RIGHT_POS.second,
                   sdl2w::TEXT_SIZE_22,
                   {255, 255, 255, 255},
                   true);
  }
}

void Render::renderWeaponUi(std::optional<VisualCard>& weapon) {
  drawSpriteHelper(window,
                   "ui_card_button_0",
                   WEAPON_UI_POS.first,
                   WEAPON_UI_POS.second,
                   true,
                   0,
                   CARD_SCALE);

  if (!weapon.has_value()) {
    drawSpriteHelper(window,
                     "card_fist_0",
                     WEAPON_UI_POS.first,
                     WEAPON_UI_POS.second,
                     true,
                     0,
                     CARD_SCALE);
  }
}

void Render::renderFleeUi(bool isDisabled) {
  drawSpriteHelper(window,
                   "ui_button_0",
                   FLEE_UI_POS.first,
                   FLEE_UI_POS.second,
                   true,
                   0,
                   CARD_SCALE);
  drawTextHelper(window,
                 TRANSLATE("Flee"),
                 FLEE_UI_POS.first,
                 FLEE_UI_POS.second,
                 sdl2w::TEXT_SIZE_22,
                 {255, 255, 255, 255},
                 true);
  if (isDisabled) {
    drawSpriteHelper(window,
                     "ui_button_disabled_0",
                     FLEE_UI_POS.first,
                     FLEE_UI_POS.second,
                     true,
                     0,
                     CARD_SCALE);
  }
}

void Render::renderDeckNumber(int numCards) {
  drawTextHelper(window,
                 std::to_string(numCards),
                 CARD_WIDTH * CARD_SCALE / 2,
                 CARD_HEIGHT * CARD_SCALE + 16,
                 sdl2w::TEXT_SIZE_22,
                 {255, 255, 255, 255},
                 true);
}

void Render::renderHealthUi(int hp,
                            int maxHp,
                            const ActionPreviewData& actionPreviewData,
                            const cardanim::CardAnim& heartAnim) {
  auto [rw, rh] = window.getDraw().getRenderSize();
  (void)rw;
  double heartScale = CARD_SCALE * cardanim::getAnimScale(heartAnim);
  drawSpriteHelper(window,
                   "ui_heart_0",
                   10 + 12 * CARD_SCALE / 2,
                   rh - 12 * CARD_SCALE / 2 - 13,
                   true,
                   0,
                   heartScale);
  drawTextHelper(window,
                 std::to_string(hp),
                 75,
                 rh - 12 * CARD_SCALE / 2 - 11,
                 sdl2w::TEXT_SIZE_36,
                 hp < maxHp ? SDL_Color{255, 83, 74, 255}
                            : SDL_Color{255, 255, 255, 255},
                 true);

  if (actionPreviewData.visible) {
    drawSpriteHelper(window,
                     "ui_arrow_up_0",
                     75,
                     rh - 12 * CARD_SCALE - 32,
                     true,
                     0,
                     CARD_SCALE);
    drawTextHelper(window,
                   std::to_string(actionPreviewData.nextHp),
                   75,
                   rh - 12 * CARD_SCALE / 2 - 90,
                   sdl2w::TEXT_SIZE_36,
                   actionPreviewData.nextHp == hp
                       ? SDL_Color{255, 255, 255, 255}
                       : (actionPreviewData.nextHp >= hp
                              ? SDL_Color{161, 239, 121, 255}
                              : SDL_Color{255, 83, 74, 255}),
                   true);
  }
}

void Render::renderEndGameScreen(const std::string& message,
                                 const std::string& instructionMessage) {
  auto [rw, rh] = window.getDraw().getRenderSize();
  window.getDraw().drawRect(0, 0, rw, rh, SDL_Color{0, 0, 0, 200});

  drawTextHelper(window,
                 message,
                 rw / 2,
                 rh / 2,
                 sdl2w::TEXT_SIZE_48,
                 {255, 255, 255, 255},
                 true);

  drawTextHelper(window,
                 instructionMessage,
                 rw / 2,
                 rh / 2 + 100,
                 sdl2w::TEXT_SIZE_22,
                 {255, 255, 255, 255},
                 true);
}

void Render::renderMenuScreen(const std::string& message,
                              const std::string& instructionMessage,
                              int numWins,
                              int menuCardsT) {
  auto [rw, rh] = window.getDraw().getRenderSize();
  window.getDraw().drawRect(0, 0, rw, rh, SDL_Color{0, 0, 0, 255});

  drawTextHelper(window,
                 message,
                 rw / 2 - 2,
                 rh / 2 - 50 + 14 - 2,
                 sdl2w::TEXT_SIZE_48,
                 {190, 100, 100, 255},
                 true);
  drawTextHelper(window,
                 message,
                 rw / 2,
                 rh / 2 - 50 + 14,
                 sdl2w::TEXT_SIZE_48,
                 {255, 255, 255, 255},
                 true);

  drawTextHelper(window,
                 instructionMessage,
                 rw / 2,
                 rh / 2 + 50,
                 sdl2w::TEXT_SIZE_22,
                 {255, 255, 255, 255},
                 true);

  drawTextHelper(window,
                 std::string(TRANSLATE("Wins")) + ": " +
                     std::to_string(numWins),
                 rw / 2,
                 rh / 2 + 12,
                 sdl2w::TEXT_SIZE_22,
                 {200, 200, 200, 255},
                 true);

  int numCardsWide = rw / CARD_WIDTH * CARD_SCALE + 1;
  int offset = transform::normalize(
      menuCardsT % 1000, 0, 1000, 0, CARD_WIDTH * CARD_SCALE);

  drawSpriteHelper(
      window, "cards_hearts_5", rw / 7, rh / 2 - 2, true, 0, cardScale);

  drawSpriteHelper(
      window, "cards_spades_3", rw * 6 / 7, rh / 2 - 2, true, 0, cardScale);

  for (int i = 0; i < numCardsWide; i++) {
    drawSpriteHelper(window,
                     "cards_back_0",
                     i * CARD_WIDTH * CARD_SCALE - CARD_WIDTH * CARD_SCALE +
                         offset,
                     0,
                     false,
                     0,
                     cardScale);
    drawSpriteHelper(window,
                     "cards_back_0",
                     i * CARD_WIDTH * CARD_SCALE - CARD_WIDTH * CARD_SCALE -
                         offset,
                     rh - CARD_HEIGHT * CARD_SCALE,
                     false,
                     0,
                     cardScale);
  }
}

} // namespace program
