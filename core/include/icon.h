#ifndef FONC_ICON_H
#define FONC_ICON_H

// назви іконок в бд зберігаються, в Swift частині просто мапляться по назві

#define ICON_MAX 63 // максимальна довжина назви іконки

// s[0] == '\0' -  означає, шо іконки нема
typedef struct {
    char s[ICON_MAX + 1]; // 'icon_name...' + '\0'
} Icon;

#endif
