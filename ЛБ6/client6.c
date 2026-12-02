#include "lab6.h"
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum { TEXT = 128 };
static bool read_text(char text[]) {
    if (!fgets(text, TEXT, stdin)) return false;
    size_t i = strcspn(text, "\r\n");
    if (i == TEXT - 1) return false;
    text[i] = '\0';
    return i > 0;
}

static bool read_int(int *value) {
    char text[TEXT], *end;
    if (!read_text(text)) return false;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno || end == text || *end || number < INT_MIN || number > INT_MAX)
        return false;
    *value = (int)number;
    return true;
}

int main(void) {
    Sport *sport = NULL;
    Football *football = NULL;
    Music *music = NULL;
    char name[TEXT], detail[TEXT];
    int minutes, sessions, status = 1;
    puts("Спорт: название, минуты, число тренировок (по одному в строке)");
    if (!read_text(name) || !read_int(&minutes) || !read_int(&sessions))
        goto cleanup;
    sport = sport_create(name, minutes, sessions);
    if (!sport) goto cleanup;

    puts("Футбол: название, минуты, число тренировок, команда");
    if (!read_text(name) || !read_int(&minutes) || !read_int(&sessions)
            || !read_text(detail)) goto cleanup;
    football = football_create(name, minutes, sessions, detail);
    if (!football) goto cleanup;

    puts("Музыка: название, минуты, инструмент");
    if (!read_text(name) || !read_int(&minutes) || !read_text(detail))
        goto cleanup;
    music = music_create(name, minutes, detail);
    if (!music) goto cleanup;

    sport_print(sport, stdout);
    putchar('\n');
    football_print(football, stdout);
    putchar('\n');
    music_print(music, stdout);
    putchar('\n');
    long long total = (long long)hobby_duration(sport_hobby(sport))
        + hobby_duration(sport_hobby(football_sport(football)))
        + hobby_duration(music_hobby(music));
    printf("Общая длительность: %lld мин\n", total);
    status = 0;

cleanup:
    sport_destroy(sport);
    football_destroy(football);
    music_destroy(music);
    if (status) fputs("Неверные данные или не удалось создать объект.\n", stderr);
    return status;
}
