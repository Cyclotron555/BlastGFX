#ifndef BlastGFX_H
#define BlastGFX_H

#if defined(_WIN32)
#  if defined(BlastGFX_BUILD)
#    define BlastGFX_API __declspec(dllexport)
#  else
#    define BlastGFX_API __declspec(dllimport)
#  endif
#else
#  define BlastGFX_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Call on the main thread. Only one window may be open at a time.
   Returns 1 on success, 0 on error. The title must be UTF-8. */
BlastGFX_API int blastgfx_open(const char *title, int width, int height);
/* Returns 1 while open, 0 when the user requests to close it. */
BlastGFX_API int blastgfx_poll(void);
BlastGFX_API void blastgfx_close(void);
/* Error text remains valid until the next SDL call. */
BlastGFX_API const char *blastgfx_error(void);

#ifdef __cplusplus
}
#endif
#endif
