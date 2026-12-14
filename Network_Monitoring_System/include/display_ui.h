#ifndef DISPLAY_UI_H
#define DISPLAY_UI_H
#include "app_messages.h"
int display_ui_init(void);
int display_ui_render(const display_message_t *message);
#endif
