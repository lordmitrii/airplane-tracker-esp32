#pragma once

#if defined(USB_REVISION)
#undef FW_UPDATE_REVISION
#define FW_UPDATE_REVISION USB_REVISION
#endif
