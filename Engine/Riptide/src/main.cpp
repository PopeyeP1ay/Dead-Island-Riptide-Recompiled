// Riptide - ReXGlue Recompiled Project

#include <rex/app/title_app.h>

#include "generated/default/Riptide_init.h"

class RiptideApp : public rex::app::TitleApp {
 public:
  RiptideApp() : TitleApp("Riptide", kPPCImageConfig) {}
};

REX_TITLE_APP(RiptideApp)
