#include "menu/menu.h"
#include "menu/gruff.h"

namespace menu {
    void build() { gruff::init(); }
    void tick()  { gruff::tick(); }
}
