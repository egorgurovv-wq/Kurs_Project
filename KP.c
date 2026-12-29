#include <stdio.h>
#include <locale.h>
#include "KP.h"

int main(void) {
    float iop[N], srv[N], ram[N];
    int times[N];
    Oneres_t res[N];
    int k = K;
    int n, choice;

    setlocale(LC_ALL, "RUS");
    setlocale(LC_NUMERIC, "C");

    n = read_file("data.txt", iop, srv, ram, times, N);
    if (n < 0) {
        if (n == -1) {
            printf("Ошибка: не удалось открыть data.txt\n");
        } else if (n == -2) {
            printf("Ошибка: файл пуст\n");
        } else if (n == -3) {
            printf("Ошибка: некорректная запись в файле\n");
        } else if (n == -4) {
            printf("Ошибка: неизвестный компонент\n");
        } else if (n == -5) {
            printf("Ошибка: слишком много отсчетов (максимум %d)\n", N);
        } else if (n == -6) {
            printf("Ошибка: неполный набор компонентов\n");
        } else if (n == -7){
            printf("Ошибка: дубликат компонента на отсчете\n");
        }
        return 1;
    }

    analyze_all(iop, srv, ram, times, n, k, L, res);

    printf("Контроль облачной инфраструктуры (IOP, SRV, RAM)\n\n");

    do {
        printf("1 - Полный отчет\n");
        printf("2 - Только инциденты\n");
        printf("3 - Статистика\n");
        printf("0 - Выход\n");
        printf("Выберите режим: ");
        if (scanf("%d", &choice) != 1) {
            break;
        }

        switch (choice) {
            case 1:
                print_report(res, n, k);
                break;
            case 2:
                print_incidents(res, n, k);
                break;
            case 3:
                print_stats(iop, srv, ram, n);
                break;
            case 0:
                printf("Выход.\n");
                break;
            default:
                printf("Нет такого пункта.\n\n");
                break;
        }
    } while (choice != 0);

    return 0;
}

void print_comp(const char name[], float q, int status, int trend, int err) {
    if (err == 1) {
        printf("%s: Ошибка вычисления (деление на ноль!)\n", name);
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

void print_report(const Oneres_t res[], int n, int k) {
    int i;

    for (i = 0; i < n; i++) {
        if (i < k) {
            printf("Для времени %d нет данных для сравнения\n", res[i].time);
        } else {
            printf("Для времени %d сравнение с %d\n", res[i].time, res[i - k].time);
            print_comp("IOP", res[i].iop.q, res[i].iop.status, res[i].iop.trend, res[i].iop.err);
            print_comp("SRV", res[i].srv.q, res[i].srv.status, res[i].srv.trend, res[i].srv.err);
            print_comp("RAM", res[i].ram.q, res[i].ram.status, res[i].ram.trend, res[i].ram.err);
            if (res[i].incident) {
                printf("Обнаружен инцидент! (Время %d, тип: %d)\n\n", res[i].inc.time, res[i].inc.type);
            } else {
                printf("Инцидентов не обнаружено\n\n");
            }
        }
    }
}

void print_incidents(const Oneres_t res[], int n, int k) {
    int i, cnt = 0;

    printf("\nИнциденты:\n");
    for (i = k; i < n; i++) {
        if (res[i].incident) {
            cnt++;
            printf("Время %d, тип: %d\n", res[i].inc.time, res[i].inc.type);
        }
    }
    printf("Всего инцидентов: %d\n\n", cnt);
}

void print_parts(const char name[], const float a[], int n) {
    int half = n / 2;
    float m1, m2;

    if (n < 2) {
        printf("%s: мало данных\n", name);
        return;
    }
    m1 = calc_mean(a, half);
    m2 = calc_mean(a + half, n - half);
    printf("%s: 1-я пол. = %.2f | 2-я пол. = %.2f | сдвиг = %+.2f\n",
           name, m1, m2, m2 - m1);
}

void print_stats(const float iop[], const float srv[], const float ram[], int n) {
    const char *names[3] = {"IOP", "SRV", "RAM"};
    float means[3], cvs[3];
    int i, top_m = 0, top_cv = 0;

    printf("\nСтатистика:\n");
    printf("IOP: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(iop, n), calc_min(iop, n), calc_max(iop, n), calc_range(iop, n), calc_cv(iop, n));
    printf("SRV: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(srv, n), calc_min(srv, n), calc_max(srv, n), calc_range(srv, n), calc_cv(srv, n));
    printf("RAM: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(ram, n), calc_min(ram, n), calc_max(ram, n), calc_range(ram, n), calc_cv(ram, n));

    printf("\nПоловины интервала:\n");
    print_parts("IOP", iop, n);
    print_parts("SRV", srv, n);
    print_parts("RAM", ram, n);

    if (n > 0) {
        means[0] = calc_mean(iop, n);
        means[1] = calc_mean(srv, n);
        means[2] = calc_mean(ram, n);

        cvs[0] = calc_cv(iop, n);
        cvs[1] = calc_cv(srv, n);
        cvs[2] = calc_cv(ram, n);

        for (i = 1; i < 3; i++) {
            if (means[i] > means[top_m]) {
                top_m = i;
            }
            if (cvs[i] > cvs[top_cv]) {
                top_cv = i;
            }
        }
        printf("\nСравнение компонентов:\n");
        printf("Макс. среднее: %s (%.2f)\n", names[top_m], means[top_m]);
        printf("Макс. разброс (CV): %s (%.1f%%)\n\n", names[top_cv], cvs[top_cv] * 100.0f);
    }
}
