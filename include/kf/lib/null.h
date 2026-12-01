#ifndef KF_NULL_H
#define KF_NULL_H

/* Psy-Q 3.0 STDDEF.H's constant, without its C-only wchar_t typedef. */
#ifndef NULL
#ifdef __cplusplus
#define NULL nullptr
#else
#define NULL 0
#endif
#endif

#endif
