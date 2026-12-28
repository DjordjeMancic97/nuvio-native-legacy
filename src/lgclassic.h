#ifndef NV_LG_CLASSIC_H
#define NV_LG_CLASSIC_H
/* LG builds use the previous TV controls. Host fixtures can exercise them
 * without linking webOS platform services. */
#ifndef NV_LG_CLASSIC_UI
#ifdef NV_WEBOS
#define NV_LG_CLASSIC_UI 1
#else
#define NV_LG_CLASSIC_UI 0
#endif
#endif
#endif
