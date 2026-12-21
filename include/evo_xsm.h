// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#ifndef EVO_XSM_H
#define EVO_XSM_H
#include <stdint.h>
#include <stddef.h>

#if defined(XSM_BUILD)
#define XSM_API __declspec(dllexport)
#else
#define XSM_API __declspec(dllimport)
#endif
#ifdef __cplusplus
extern "C" {
#endif

/* Windows x64, C ABI v1. Each handle has one owner. Serialize all calls on it. */
typedef struct xsm_reader xsm_reader;
enum { XSM_OK = 0, XSM_WAITING = 1, XSM_BUFFER = 2, XSM_INVALID = -1,
       XSM_IO = -2, XSM_INTERNAL = -3 };
enum { XSM_MANUAL = 0, XSM_LIVE = 1 };

XSM_API uint32_t xsm_abi_version(void);
/* Live: null log_path selects Saved Games\ACE\Logs. Manual: pass null. */
XSM_API xsm_reader* xsm_create(int mode, const char* log_path_utf8);
XSM_API void xsm_destroy(xsm_reader* reader);
XSM_API int xsm_reset(xsm_reader* reader);
/* Live only. Poll at about 20 Hz. Never starts EVO or writes game memory. */
XSM_API int xsm_poll(xsm_reader* reader);
/* Manual only. Feed newline-delimited EVO log bytes, including partial lines. */
XSM_API int xsm_feed_log(xsm_reader* reader, const void* bytes, size_t length);
/* Manual only. Supply a complete matching season JSON after the grid, or
   binary .sessionresults after Ended. A mismatched file returns XSM_INVALID. */
XSM_API int xsm_feed_season(xsm_reader* reader, const void* data, size_t length);
XSM_API int xsm_feed_results(xsm_reader* reader, const void* data, size_t length);
/* Manual only. Graphics is required. Physics and static can be NULL,0.
   Packets use EVO 0.10.2 byte layouts. time_ms is Unix milliseconds. */
XSM_API int xsm_feed_memory(xsm_reader* reader, uint64_t time_ms,
    const void* graphics, size_t graphics_size, const void* physics, size_t physics_size,
    const void* metadata, size_t metadata_size);
/* Both modes. required includes the UTF-8 terminating NUL. Probe with NULL,0.
   Caller owns dst. Insufficient capacity leaves dst untouched. */
XSM_API int xsm_snapshot_json(xsm_reader* reader, char* dst, size_t capacity, size_t* required);
/* Borrowed UTF-8 text, valid until next operation on this handle. */
XSM_API const char* xsm_last_error(const xsm_reader* reader);
#ifdef __cplusplus
}
#endif
#endif
