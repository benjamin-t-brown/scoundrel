#include "Dispatch.h"
#include "game/state.h"
#include "lib/sdl2w/Logger.h"

namespace program {

Dispatch Dispatch::singleton = Dispatch();

Dispatch& Dispatch::get() { return Dispatch::singleton; }

void Dispatch::init(State* state) {
  if (state == nullptr) {
    LOG(ERROR) << "Dispatch::init window is nullptr" << LOG_ENDL;
    return;
  }
  Dispatch::singleton.state = state;
}

void Dispatch::addAction(std::unique_ptr<actions::AbstractAction> action) {
  // logger::debug(("[ACTION] Adding action: " + action->getName()).c_str());
  actions.push_back(std::move(action));
}

void Dispatch::update() {
  if (!actions.empty()) {
    // prevents infinite loop if an action adds another action
    std::vector<std::unique_ptr<actions::AbstractAction>> actionsCopy;
    actionsCopy.swap(actions);
    for (auto& actionPtr : actionsCopy) {
      auto& action = *actionPtr;
      // logger::debug(("[ACTION] Invoking action: " +
      // action.getName()).c_str());
      action.execute(state);
    }
  }
}

} // namespace program