/* tchar.h - the FB Alpha text helpers, narrow characters only (port header for ZZSystem16). */
#ifndef ZZS_TCHAR_H
#define ZZS_TCHAR_H
#include <stdint.h>
#include <string.h>
#define TCHAR char
#define _T(x) x
#define _tcslen strlen
#define _tcscpy(to, from) strcpy(to, from)
#define _tcsncpy strncpy
#define _tcsncmp strncmp
#define _tcsstr strstr
#endif
