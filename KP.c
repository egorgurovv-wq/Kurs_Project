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

typedef struct{
    float q;
    int err;
}Qres_t; 

Qres_t calc_Q(float n, float p);  // вычисление Q и поиск  ошибок
int check_Q(float q, float l); // проверка условия Q
int get_trend(float q, int err); // поиск тренда компонента(растет или падает)
int check_incident(int iop_trend, int srv_trend, int ram_trend); // проверка случился инцидент или нет
void print_component_result(const char name[], float q, int status, int trend, int err);
void load_test_data(float iop[], float srv[], float ram[]); // Ввод данных компонентов
void print_otchet(float iop[], float srv[], float ram[], float l, int k); // Вывод полного отчета
void print_incident(float iop[], float srv[], float ram[], int k); // Вывод информации об инцидентах


int main() {
    float l = 2.0;
    float iop[N], srv[N], ram[N];
    int choice;
    int k = K;

    setlocale(LC_ALL, "RUS");
    load_test_data(iop, srv, ram);

    printf("Программа контроля облачной инфраструктуры\n");

    do {
        printf("=== Меню режима работы ===\n");
        printf("1 - Полный отчет (все отсчеты и компоненты)\n");
        printf("2 - Только инциденты\n");
        printf("0 - Выход\n");
        printf("Выберите режим: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                print_otchet(iop, srv, ram, l, k);
                break;

            case 2: {
                print_incident(iop, srv, ram, k);
                break;
            }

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



void load_test_data(float iop[], float srv[], float ram[]) {
    float temp_iop[N] = {43.7f, 44.2f, 44.7f, 50.6f, 51.1f};
    float temp_srv[N] = {53.8f, 57.2f, 55.2f, 53.2f, 51.2f};
    float temp_ram[N] = {32.0f, 31.3f, 30.6f, 35.2f, 34.5f};

    for (int i = 0; i < N; i++) {
        iop[i] = temp_iop[i];
        srv[i] = temp_srv[i];
        ram[i] = temp_ram[i];
    }
}

Qres_t calc_Q(float n, float p){
    Qres_t res = {0.0f, 0};

    if (!isfinite(n) || !isfinite(p)){
        res.err = 2;
    }else if (p ==0.0f){
        res.err = 1;
    }else{
        res.q = (n-p)/p;
        if (!isfinite(res.q)){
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

int check_incident(int iop_trend, int srv_trend, int ram_trend){
    int q_up = iop_trend == 1 || srv_trend == 1 || ram_trend == 1;
    int q_fall = iop_trend == -1 || srv_trend == -1 || ram_trend == -1;
    return q_up && q_fall;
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



void print_otchet(float iop[], float srv[], float ram[], float l, int k){
    int i, time;
    int inc_count = 0;
    Incident inc;

    for (i = 0; i < N; i++) {
                    int time = i + 1;
                    if (i < k) {
                        printf("Для времени %dс нет данных для сравнения\n", time);
                    } else {
                        Qres_t iop_res = calc_Q(iop[i], iop[i-k]);
                        Qres_t srv_res = calc_Q(srv[i], srv[i-k]);
                        Qres_t ram_res = calc_Q(ram[i], ram[i-k]);

                        int iop_err = iop_res.err;
                        int srv_err = srv_res.err;
                        int ram_err = ram_res.err;

                        float iop_q = iop_res.q;
                        float srv_q = srv_res.q;
                        float ram_q = ram_res.q;

                        int iop_status = check_Q(iop_q, l);
                        int srv_status = check_Q(srv_q, l);
                        int ram_status = check_Q(ram_q, l);

                        int iop_trend = get_trend(iop_q, iop_err);
                        int srv_trend = get_trend(srv_q, srv_err);
                        int ram_trend = get_trend(ram_q, ram_err);

                        int incident = check_incident(iop_trend, srv_trend, ram_trend);

                        printf("\nДля времени %dс сравнение с %dс\n", time, time - k);
                        print_component_result("IOP", iop_q, iop_status, iop_trend, iop_err);
                        print_component_result("SRV", srv_q, srv_status, srv_trend, srv_err);
                        print_component_result("RAM", ram_q, ram_status, ram_trend, ram_err);
                        if (incident) {
                            Incident inc;
                            inc.time = time;
                            inc.type = 1;
                            inc.value = fabsf(iop_q);
                            inc.count = 3;
                            inc.duration = 1;
                            printf("Обнаружен инцидент! (время: %d, тип: %d)\n\n", inc.time, inc.type);
                        } else {
                            printf("Инцидентов не обнаружено.\n\n");
                        }
                    }
                }
}

void print_incident(float iop[], float srv[], float ram[], int k){
                int i, time;
                int inc_count = 0;
                Incident inc;

                printf("\n--- Инциденты ---\n");
                for (i = k; i < N; i++) {
                    int time = i + 1;

                    Qres_t iop_res = calc_Q(iop[i], iop[i-k]);
                    Qres_t srv_res = calc_Q(srv[i], srv[i-k]);
                    Qres_t ram_res = calc_Q(ram[i], ram[i-k]);

                    int iop_err = iop_res.err;
                    int srv_err = srv_res.err;
                    int ram_err = ram_res.err;

                    float iop_q = iop_res.q;
                    float srv_q = srv_res.q;
                    float ram_q = ram_res.q;

                    int iop_trend = get_trend(iop_q, iop_err);
                    int srv_trend = get_trend(srv_q, srv_err);
                    int ram_trend = get_trend(ram_q, ram_err);

                    int incident = check_incident(iop_trend, srv_trend, ram_trend);

                    if (incident) {
                        Incident inc;
                        time = i + 1;
                        inc.time = time;
                        inc.type = 1;
                        inc.value = fabsf(iop_q);
                        inc.count = 3;
                        inc.duration = 1;
                        inc_count++;
                        printf("Обнаружен инцидент! (время: %dс, тип: %d)\n", inc.time, inc.type);
                    }
                }
                printf("Всего инцидентов: %d\n\n", inc_count);
}