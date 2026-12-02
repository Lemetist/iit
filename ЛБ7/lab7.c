#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Engine Engine;
typedef struct { void (*print)(const Engine *, FILE *); } Printable;
typedef struct { double (*power)(const Engine *); } Powered;
typedef struct { const char *(*fuel)(const Engine *); } Fueled;

struct Engine {
    double kw;
    const char *(*type)(const Engine *);
    const Printable *printable;
    const Powered *powered;
    const Fueled *fueled;
};

typedef struct { Engine base; } CombustionEngine;
typedef struct { CombustionEngine base; } Diesel;
typedef struct { Engine base; } JetEngine;

static double engine_power(const Engine *engine) { return engine->kw; }

static void engine_print(const Engine *engine, FILE *out) {
    fprintf(out, "%s: %g кВт, %s\n", engine->type(engine),
            engine->powered->power(engine), engine->fueled->fuel(engine));
}

static const char *petrol_type(const Engine *e) {
    (void)e;
    return "Бензиновый ДВС";
}
static const char *diesel_type(const Engine *e) {
    (void)e;
    return "Дизель";
}
static const char *jet_type(const Engine *e) {
    (void)e;
    return "Турбореактивный двигатель";
}
static const char *petrol_fuel(const Engine *e) { (void)e; return "бензин"; }
static const char *diesel_fuel(const Engine *e) {
    (void)e;
    return "дизельное топливо";
}
static const char *jet_fuel(const Engine *e) {
    (void)e;
    return "авиационный керосин";
}

static const Printable printable = {engine_print};
static const Powered powered = {engine_power};
static const Fueled petrol = {petrol_fuel}, diesel = {diesel_fuel},
                    jet = {jet_fuel};

static bool engine_init(Engine *engine, double kw,
                        const char *(*type)(const Engine *), const Fueled *fuel) {
    if (!isfinite(kw) || kw <= 0) return false;
    *engine = (Engine){kw, type, &printable, &powered, fuel};
    return true;
}

static bool combustion_init(CombustionEngine *e, double kw) {
    return engine_init(&e->base, kw, petrol_type, &petrol);
}

static bool diesel_init(Diesel *e, double kw) {
    if (!combustion_init(&e->base, kw)) return false;
    e->base.base.type = diesel_type;
    e->base.base.fueled = &diesel;
    return true;
}

static bool jet_init(JetEngine *e, double kw) {
    return engine_init(&e->base, kw, jet_type, &jet);
}

int main(void) {
    puts("Введите мощности бензинового ДВС, дизеля и реактивного двигателя, кВт:");
    double a, b, c;
    if (scanf("%lf %lf %lf", &a, &b, &c) != 3) {
        fputs("Ожидались три числа\n", stderr);
        return 1;
    }
    CombustionEngine first;
    Diesel second;
    JetEngine third;
    if (!combustion_init(&first, a) || !diesel_init(&second, b)
            || !jet_init(&third, c)) {
        fputs("Мощность должна быть положительной и конечной\n", stderr);
        return 1;
    }
    const Engine *engines[] = {&first.base, &second.base.base, &third.base};
    for (size_t i = 0; i < sizeof engines / sizeof engines[0]; ++i) {
        const Engine *engine = engines[i];
        engine->printable->print(engine, stdout);
    }
    return 0;
}
