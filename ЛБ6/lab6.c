#include "lab6.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

enum { TEXT = 128 };
struct Hobby { char name[TEXT]; int minutes; };
struct Sport { Hobby base; int sessions; };
struct Football { Sport base; char team[TEXT]; };
struct Music { Hobby base; char instrument[TEXT]; };

static bool valid_text(const char *text) {
    return text && *text && strlen(text) < TEXT;
}

static bool hobby_init(Hobby *value, const char *name, int minutes) {
    if (!valid_text(name) || minutes <= 0) return false;
    strcpy(value->name, name);
    value->minutes = minutes;
    return true;
}

static bool sport_init(Sport *value, const char *name, int minutes,
                       int sessions) {
    if (sessions <= 0 || !hobby_init(&value->base, name, minutes)) return false;
    value->sessions = sessions;
    return true;
}

Sport *sport_create(const char *name, int minutes, int sessions) {
    Sport *value = malloc(sizeof *value);
    if (value && !sport_init(value, name, minutes, sessions)) {
        free(value);
        value = NULL;
    }
    return value;
}

Football *football_create(const char *name, int minutes, int sessions,
                          const char *team) {
    if (!valid_text(team)) return NULL;
    Football *value = malloc(sizeof *value);
    if (value && !sport_init(&value->base, name, minutes, sessions)) {
        free(value);
        return NULL;
    }
    if (value) strcpy(value->team, team);
    return value;
}

Music *music_create(const char *name, int minutes, const char *instrument) {
    if (!valid_text(instrument)) return NULL;
    Music *value = malloc(sizeof *value);
    if (value && !hobby_init(&value->base, name, minutes)) {
        free(value);
        return NULL;
    }
    if (value) strcpy(value->instrument, instrument);
    return value;
}

const Hobby *sport_hobby(const Sport *value) { return &value->base; }
const Sport *football_sport(const Football *value) { return &value->base; }
const Hobby *music_hobby(const Music *value) { return &value->base; }
int hobby_duration(const Hobby *value) { return value->minutes; }

static void hobby_print(const Hobby *value, FILE *out) {
    fprintf(out, "%s, %d мин", value->name, value->minutes);
}

void sport_print(const Sport *value, FILE *out) {
    hobby_print(&value->base, out);
    fprintf(out, ", тренировок в неделю: %d", value->sessions);
}

void football_print(const Football *value, FILE *out) {
    sport_print(&value->base, out);
    fprintf(out, ", команда: %s", value->team);
}

void music_print(const Music *value, FILE *out) {
    hobby_print(&value->base, out);
    fprintf(out, ", инструмент: %s", value->instrument);
}

void sport_destroy(Sport *value) { free(value); }
void football_destroy(Football *value) { free(value); }
void music_destroy(Music *value) { free(value); }
