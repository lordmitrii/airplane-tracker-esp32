#pragma once

// just flash passes USB_REVISION so OTA does not replace the build with an older release.
#if defined(USB_REVISION)
#undef FW_UPDATE_REVISION
#define FW_UPDATE_REVISION USB_REVISION
#endif
