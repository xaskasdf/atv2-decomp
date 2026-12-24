/* quadzilla_ui_event_handler.h - the game's page event handler (TU
 * QuadzillaUIEventHandler.cpp, 0x2ff820-0x2ffbff), for the curated TUs:
 * the UI's widget event handler (ui.h) that also hands its page the
 * network's messages and, in a network game, lets only the first pad
 * steer the console's own racer.
 */
#ifndef CURATED_QUADZILLA_UI_EVENT_HANDLER_H
#define CURATED_QUADZILLA_UI_EVENT_HANDLER_H

#include "curated/ui.h"                 /* UIWidgetEventHandler */
#include "curated/vtables.h"

struct QuadzillaUIPage;
struct ControlEvent;

/* QuadzillaUIEventHandler (vtable 0x45f850 : UIWidgetEventHandler, 0x50 B
   made) */
typedef struct QuadzillaUIEventHandler {
    UIWidgetEventHandler base;      /* +0x00 (0x40 B) */
    struct QuadzillaUIPage *page;   /* +0x40 its page (0 until Init) */
    struct UIManager *manager;      /* +0x44 */
    UIGlobalManager *global;        /* +0x48 the manager's */
    u8          pad4c[4];
} QuadzillaUIEventHandler;

#define QUIEVENTHANDLER_VTABLE  (QuadzillaUIEventHandler_vtable)

QuadzillaUIEventHandler *QuadzillaUIEventHandler_ctor(QuadzillaUIEventHandler *self,
                                                      int active);              /* 0x002ff820 */
QuadzillaUIEventHandler *QuadzillaUIEventHandler_dtor(QuadzillaUIEventHandler *self,
                                                      short flag);              /* 0x002ff860 */
QuadzillaUIEventHandler *QuadzillaUIEventHandler_Init(QuadzillaUIEventHandler *self,
                                                      struct QuadzillaUIPage *page,
                                                      struct UIManager *manager); /* 0x002ff8c0 */
int   QuadzillaUIEventHandler_Tick(QuadzillaUIEventHandler *self, float dt);    /* 0x002ff910 */
int   QuadzillaUIEventHandler_KeyDown(QuadzillaUIEventHandler *self, struct ControlEvent *ev,
                                      s32 a2);                                  /* 0x002ffb00 */
int   QuadzillaUIEventHandler_MapKey(QuadzillaUIEventHandler *self, struct ControlEvent *ev,
                                     s32 a2, s32 *pad, s32 *key);               /* 0x002ffb10 */
int   ContainerList_NetMessage_Remove(ContainerList *self, void *item);         /* 0x002ffb80 */

#endif /* CURATED_QUADZILLA_UI_EVENT_HANDLER_H */
