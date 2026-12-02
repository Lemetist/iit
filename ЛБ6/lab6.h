#ifndef LAB6_H
#define LAB6_H
#include <stdio.h>

typedef struct Hobby Hobby;
typedef struct Sport Sport;
typedef struct Football Football;
typedef struct Music Music;

Sport *sport_create(const char *name, int minutes, int sessions);
Football *football_create(const char *name, int minutes, int sessions,
                          const char *team);
Music *music_create(const char *name, int minutes, const char *instrument);
const Hobby *sport_hobby(const Sport *value);
const Sport *football_sport(const Football *value);
const Hobby *music_hobby(const Music *value);
int hobby_duration(const Hobby *value);
void sport_print(const Sport *value, FILE *out);
void football_print(const Football *value, FILE *out);
void music_print(const Music *value, FILE *out);
void sport_destroy(Sport *value);
void football_destroy(Football *value);
void music_destroy(Music *value);
#endif
