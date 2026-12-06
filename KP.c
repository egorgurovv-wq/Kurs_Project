#include <stdio.h>
#include <math.h>
#include <locale.h>

#define K 2
#define N 5

typedef struct {
    int time;
    int type;
    float value;
    int count;
    int duration;
} Incident;

typedef struct {
    float q;
    int err;
} Qres_t;

typedef struct {
    float q;
    int status;
    int trend;
    int err;
} Compres_t;

typedef struct {
    int time;
    Compres_t iop;
    Compres_t srv;
    Compres_t ram;
    int incident;
    Incident inc;
} Oneres_t;

int is_finite_f(float x);                                                       /* Проверка числа на NaN и inf */
Qres_t calc_Q(float n, float p);                                                /* Вычисление Q и поиск ошибок */
int check_Q(float q, float l);                                                  /* Проверка условия |Q| > L */
int get_trend(float q, int err);                                                /* Определение тренда компонента */
int check_incident(int iop_trend, int srv_trend, int ram_trend);                /* Проверка возникновения инцидента */
Compres_t analyze_component(float cur, float prev, float l);                    /* Расчёт Q, состояния и тренда компонента */
Oneres_t analyze_one(float iop[], float srv[], float ram[], int i, int k, float l); /* Анализ одного отсчёта */
void analyze_all(float iop[], float srv[], float ram[], int n, int k, float l, Oneres_t results[]); /* Расчёт всех отсчётов */
void load_test_data(float iop[], float srv[], float ram[]);                     /* Загрузка контрольных данных */
void print_component_result(const char name[], float q, int status, int trend, int err); /* Вывод результата компонента */
void print_report(Oneres_t results[], int n, int k);                            /* Вывод полного отчёта */
void print_incidents(Oneres_t results[], int n, int k);                         /* Вывод списка инцидентов */

int main(void) {
    float l = 2.0f;
    float iop[N], srv[N], ram[N];
    int choice = -1;
    int k = K;
    int ch;
    Oneres_t results[N];

    if (setlocale(LC_ALL, "RUS") == NULL) {
        setlocale(LC_ALL, "");
    }

    load_test_data(iop, srv, ram);
    analyze_all(iop, srv, ram, N, k, l, results);

    printf("Программа контроля облачной инфраструктуры.\n");
    printf("Рассчитывает относительное изменение показателей IOP, SRV, RAM,\n");
    printf("определяет их состояние и выявляет инциденты.\n\n");

    do {
        printf("=== Меню режима работы ===\n");
        printf("1 - Полный отчет (все отсчеты и компоненты)\n");
        printf("2 - Только инциденты\n");
        printf("0 - Выход\n");
        printf("Выберите режим: ");

        if (scanf("%d", &choice) != 1) {
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
            choice = -1;
            printf("Ошибка ввода. Введите число 1, 2 или 0.\n\n");
            continue;
        }

        switch (choice) {
            case 1:
                print_report(results, N, k);
                break;

            case 2:
                print_incidents(results, N, k);
                break;

            case 0:
                printf("Выход из программы.\n");
                break;

            default:
                printf("Неизвестный пункт меню. Выберите 1, 2 или 0.\n\n");
                break;
        }
    } while (choice != 0);

    return 0;
}

int is_finite_f(float x) {
    return (x == x) && ((x - x) == 0.0f);
}

void load_test_data(float iop[], float srv[], float ram[]) {
    int i;
    float temp_iop[N] = {43.7f, 44.2f, 44.7f, 50.6f, 51.1f};
    float temp_srv[N] = {53.8f, 57.2f, 55.2f, 53.2f, 51.2f};
    float temp_ram[N] = {32.0f, 31.3f, 30.6f, 35.2f, 34.5f};

    for (i = 0; i < N; i++) {
        iop[i] = temp_iop[i];
        srv[i] = temp_srv[i];
        ram[i] = temp_ram[i];
    }
}

Qres_t calc_Q(float n, float p) {
    Qres_t res = {0.0f, 0};

    if (!is_finite_f(n) || !is_finite_f(p)) {
        res.err = 2;
    } else if (p == 0.0f) {
        res.err = 1;
    } else {
        res.q = (n - p) / p;
        if (!is_finite_f(res.q)) {
            res.q = 0.0f;
            res.err = 2;
        }
    }

    return res;
}

int check_Q(float q, float l) {
    return fabsf(q) > l;
}

int get_trend(float q, int err) {
    if (err != 0) {
        return 0;
    }
    if (q > 0.0f) {
        return 1;
    } else if (q < 0.0f) {
        return -1;
    } else {
        return 0;
    }
}

int check_incident(int iop_trend, int srv_trend, int ram_trend) {
    int q_up;
    int q_fall;

    q_up = (iop_trend == 1) || (srv_trend == 1) || (ram_trend == 1);
    q_fall = (iop_trend == -1) || (srv_trend == -1) || (ram_trend == -1);

    return q_up && q_fall;
}

Compres_t analyze_component(float cur, float prev, float l) {
    Compres_t comp;
    Qres_t res;

    res = calc_Q(cur, prev);
    comp.q = res.q;
    comp.err = res.err;
    comp.status = (comp.err == 0) ? check_Q(comp.q, l) : 0;
    comp.trend = get_trend(comp.q, comp.err);

    return comp;
}

Oneres_t analyze_one(float iop[], float srv[], float ram[], int i, int k, float l) {
    Oneres_t one;

    one.time = i + 1;
    one.iop = analyze_component(iop[i], iop[i - k], l);
    one.srv = analyze_component(srv[i], srv[i - k], l);
    one.ram = analyze_component(ram[i], ram[i - k], l);
    one.incident = check_incident(one.iop.trend, one.srv.trend, one.ram.trend);

    one.inc.time = one.time;
    one.inc.type = one.incident ? 1 : 0;
    one.inc.value = one.incident ? fabsf(one.iop.q) : 0.0f;
    one.inc.count = 3;
    one.inc.duration = 1;

    return one;
}

void analyze_all(float iop[], float srv[], float ram[], int n, int k, float l, Oneres_t results[]) {
    int i;

    for (i = 0; i < n; i++) {
        if (i < k) {
            results[i].time = i + 1;
            results[i].iop.q = 0.0f;
            results[i].iop.status = 0;
            results[i].iop.trend = 0;
            results[i].iop.err = 0;
            results[i].srv = results[i].iop;
            results[i].ram = results[i].iop;
            results[i].incident = 0;
            results[i].inc.time = i + 1;
            results[i].inc.type = 0;
            results[i].inc.value = 0.0f;
            results[i].inc.count = 0;
            results[i].inc.duration = 0;
        } else {
            results[i] = analyze_one(iop, srv, ram, i, k, l);
        }
    }
}

void print_component_result(const char name[], float q, int status, int trend, int err) {
    if (err == 1) {
        printf("%s: Ошибка вычисления (деление на ноль!)\n", name);
        return;
    }
    if (err != 0) {
        printf("%s: Ошибка вычисления (недопустимое значение!)\n", name);
        return;
    }

    printf("%s: Q = %+.3f | ", name, q);
    if (status == 1) {
        printf("Состояние: ТРЕВОГА | ");
    } else {
        printf("Состояние: НОРМА | ");
    }

    if (trend == 1) {
        printf("Тенденция: РОСТ\n");
    } else if (trend == -1) {
        printf("Тенденция: СНИЖЕНИЕ\n");
    } else {
        printf("Тенденция: БЕЗ ИЗМЕНЕНИЙ\n");
    }
}

void print_report(Oneres_t results[], int n, int k) {
    int i;
    int time;
    Incident inc;

    printf("\n=== Полный отчет ===\n");
    for (i = 0; i < n; i++) {
        time = results[i].time;
        if (i < k) {
            printf("Для времени %dс нет данных для сравнения.\n", time);
        } else {
            printf("\nДля времени %dс сравнение с %dс:\n", time, time - k);
            print_component_result("IOP", results[i].iop.q, results[i].iop.status, results[i].iop.trend, results[i].iop.err);
            print_component_result("SRV", results[i].srv.q, results[i].srv.status, results[i].srv.trend, results[i].srv.err);
            print_component_result("RAM", results[i].ram.q, results[i].ram.status, results[i].ram.trend, results[i].ram.err);
            if (results[i].incident) {
                inc = results[i].inc;
                printf("Обнаружен инцидент! (время: %dс, тип: %d)\n", inc.time, inc.type);
            } else {
                printf("Инцидентов не обнаружено.\n");
            }
        }
    }
    printf("\n");
}

void print_incidents(Oneres_t results[], int n, int k) {
    int i;
    int inc_count = 0;
    Incident inc;

    printf("\n=== Инциденты ===\n");
    for (i = k; i < n; i++) {
        if (results[i].incident) {
            inc = results[i].inc;
            inc_count++;
            printf("Обнаружен инцидент! (время: %dс, тип: %d)\n", inc.time, inc.type);
        }
    }
    printf("Всего инцидентов: %d\n\n", inc_count);
}
