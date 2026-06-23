// כל ה-Milestones: BOOL, TRUE, FALSE, INF — הגדרות בסיסיות שכל קובץ משתמש בהן
// הגדרות משותפות בכל המודולים
#ifndef OS_FINALPROJECT_COMMON_H
#define OS_FINALPROJECT_COMMON_H

#include <limits.h>

// בוליאני סטנדרטי משום ש-C99 אולי לא זמין
#define BOOL int
#define TRUE 1
#define FALSE 0

// השתקת אזהרות של פרמטרים לא בשימוש
#define UNREFERENCED_PARAMETER(x) (void)x;

// ערך סמן עבור "אינסופי" באלגוריתם dijkstra
#define INF INT_MAX

#endif //OS_FINALPROJECT_COMMON_H
