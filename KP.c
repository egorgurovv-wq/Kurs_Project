#include <stdio.h>
#include <math.h>
#include <locale.h>
#include <string.h>


#define K 2
#define N 100
#define L 2.0f
#define D 25.0f
#define COMP_COUNT 3
#define INC_DURATION 1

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

typedef struct{
    float q;
    int status;
    int trend;
    int err;
} Compres_t;

typedef struct{
    int time;
    Compres_t iop;
    Compres_t srv;
    Compres_t ram;
    int incident;
    Incident inc;
} Oneres_t;

Qres_t calc_Q(float n, float p);  // вычисление Q и поиск  ошибок
int check_Q(float q, float l); // проверка условия Q
int get_trend(float q, int err); // поиск тренда компонента(растет или падает)
int check_incident(int iop_trend, int srv_trend, int ram_trend); // проверка случился инцидент или нет
void print_component_result(const char name[], float q, int status, int trend, int err);
void print_report(Oneres_t results[], int n, int k); // Вывод полного отчета
void print_incidents(Oneres_t results[], int n, int k); // Вывод информации об инцидентах
void analyze_all(float iop[], float srv[], float ram[], int n, int k, float l, Oneres_t results[]); // расчет всех отсчетов
Oneres_t analyze_one(float iop[], float srv[], float ram[], int i, int k, float l); // Анализ одного отсчета
Compres_t compras(float Cur, float prev, float l); // Расчет Q, состояния и трендов
int load_file(const char file[], float iop[], float srv[], float ram[], int times[], int max_n); // Чтение данных из файла
int save_value(const char name[], float znach, int idx, float iop[], float srv[], float ram[]); //Сохранить значение 
int find_time_index(const int times[], int n, int t); // Проверка времени
Oneres_t empty_res(int time); // Пустой результат для первых k отсчетов

float calc_mean(const float a[], int n);  // Среднее
float calc_min(const float a[], int n);   // Минимум
float calc_max(const float a[], int n);   // Максимум
float calc_range(const float a[], int n); // Размах
float calc_cv(const float a[], int n);    // Коэффициент вариации
void compare_interval_parts(const char name[], const float a[], int n);
void compare_components(const float iop[], const float srv[], const float ram[], int n);
void print_stats_report(const float iop[], const float srv[], const float ram[], int n);





int main() {
    float iop[N], srv[N], ram[N];
    int times[N];
    int choice;
    int k = K;
    int n;
    Oneres_t results[N];

    setlocale(LC_ALL, "RUS");
    setlocale(LC_NUMERIC, "C");
    
    n = load_file("data.txt", iop, srv, ram, times, N);

    analyze_all(iop, srv, ram, n, k, L, results);

    printf("Программа контроля облачной инфраструктуры\n");
    printf("Рассчитываем относительное изменение показателей IOP, SRV, RAM \n");
    printf("Определяет их состояние и выявляет инциденты.\n\n");

    do {
        printf("=== Меню режима работы ===\n");
        printf("1 - Полный отчет (все отсчеты и компоненты)\n");
        printf("2 - Только инциденты\n");
        printf("3 - Статистика\n");
        printf("0 - Выход\n");
        printf("Выберите режим: ");
        if (scanf("%d", &choice) != 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
            choice = -1;
            printf("Ошибка ввода.\n");
            continue;
        }

        switch (choice) {
            case 1:
                print_report(results, n, k);
                break;

            case 2: {
                print_incidents(results, n, k);
                break;
            }
            case 3: {
                print_stats_report(iop, srv, ram, n);
                break;
            }

            case 0:
                printf("Выход из программы.\n");
                break;

            default:
                printf("Неизвестный пункт меню.\n\n");
                break;
        }
    } while (choice != 0);

    return 0;
}



void load_test_data(float iop[], float srv[], float ram[]) {
    int i;

    float temp_iop[N] = {43.7f, 44.2f, 44.7f, 50.6f, 51.1f};
    float temp_srv[N] = {53.8f, 57.2f, 55.2f, 53.2f, 51.2f};
    float temp_ram[N] = {32.0f, 31.3f, 30.6f, 35.2f, 34.5f};

    for (i = 0 ; i < N; i++) {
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
    int q_up, q_fall;

    q_up = iop_trend == 1 || srv_trend == 1 || ram_trend == 1;
    q_fall = iop_trend == -1 || srv_trend == -1 || ram_trend == -1;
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



void print_report(Oneres_t results[], int n, int k){
    int i, time;
    Incident inc;

    for (i=0; i<n; i++){
        time = results[i].time;
        if (i<k){
            printf("Для времени %d нет данных для сравнения\n", time);
        }else{
            printf("Для времени %d сравнение с %d \n", time, time - k);
            print_component_result("IOP", results[i].iop.q, results[i].iop.status, results[i].iop.trend, results[i].iop.err);
            print_component_result("SRV", results[i].srv.q, results[i].srv.status, results[i].srv.trend, results[i].srv.err);
            print_component_result("RAM", results[i].ram.q, results[i].ram.status, results[i].ram.trend, results[i].ram.err);
            if (results[i].incident){
                inc = results[i].inc;
                printf("Обнаружен инцидент! (Время %d, тип: %d)\n\n", inc.time, inc.type);
            }else{
                printf("Инцидентов не обнаружено\n\n");
            }
        }
    }
}

void print_incidents(Oneres_t results[], int n, int k){
                int i;
                int inc_count = 0;
                Incident inc;

                printf("\n =========Инциденты=======\n");
                for (i=k; i<n; i++){
                    if (results[i].incident){
                        inc = results[i].inc;
                        inc_count++;
                        printf("Обнаружен ицидент! (время %d, тип: %d)\n", inc.time, inc.type);
                    }
                }
                printf("Всего инцидентов: %d\n", inc_count);
}

void analyze_all(float iop[], float srv[], float ram[], int n, int k, float l, Oneres_t results[]){
    int i;

    for(i=0 ; i<n; i++){
        if (i < k){
            results[i] = empty_res(i+1);
        }else{
            results[i]=analyze_one(iop, srv, ram, i, k, l);
        }
    }
}


Compres_t compras(float cur, float prev, float l){
    Compres_t comp;
    Qres_t res;

    res = calc_Q(cur, prev);
    comp.q = res.q;
    comp.err = res.err;
    comp.status = (comp.err ==0) ? check_Q(comp.q, l) : 0;
    comp.trend = get_trend(comp.q, comp.err);

    return comp;
}

Oneres_t analyze_one(float iop[], float srv[], float ram[], int i, int k, float l){
    Oneres_t one;
    float max_q;


    if (i<k || k<=0){
        return empty_res(i +1);
    }
    one.time = i+1;
    one.iop = compras(iop[i], iop[i-k], l);
    one.srv = compras(srv[i], srv[i-k], l);
    one.ram = compras(ram[i], ram[i-k], l);
    one.incident = check_incident(one.iop.trend, one.srv.trend, one.ram.trend);

    max_q = fabsf(one.iop.q);
    if (fabsf(one.srv.q) > max_q) {
        max_q = fabsf(one.srv.q);
    }
    if (fabsf(one.ram.q) > max_q){
        max_q = fabsf(one.ram.q);
    }
    one.inc.time = one.time;
    if (one.incident){
        one.inc.type = 1;
        one.inc.value = max_q;
    } else{
        one.inc.type= 0;
        one.inc.value = 0.0f;
    }
    one.inc.count =COMP_COUNT;
    one.inc.duration = INC_DURATION;

    return one;
}

int find_time_index(const int times[], int n, int t) {
    int i;
    for (i=0; i< n; i++) {
        if (times[i]== t) {
            return i;
        }
    }
    return -1;
}

int save_value(const char name[], float znach, int idx, float iop[], float srv[], float ram[]) {
    if (strcmp(name , "IOP") == 0){
        iop[idx] =znach;
        return 0;
    } else if (strcmp(name, "SRV") == 0) {
        srv[idx] =znach;
        return 0;
    } else if (strcmp(name, "RAM") == 0){
        ram[idx] = znach;
        return 0;
    }


    printf("Ошибка - неизвестный компонент %s\n", name);
    return -1;
}


int load_file(const char file[], float iop[], float srv[], float ram[], int times[], int max_n) {
    FILE *fp;
    float znach;
    int t;
    char name[10];
    int counts[N];
    int n = 0;
    int idx, i, rc;


    fp = fopen(file, "r");
    if (fp == NULL) {
        printf("Ошибка: не удалось открыть файл %s\n", file);
        return -1;
    }

    while ((rc = fscanf(fp, "%f %d %9s", &znach, &t, name)) == 3) {
        if (!isfinite(znach) || t <= 0) {
            printf("Ошибка: некорректные данные (X=%.2f, T=%d)\n", znach, t);
            fclose(fp);
            return -1;
        }

        idx = find_time_index(times, n, t);
        if (idx == -1) {
            if (n >= max_n) {
                printf("Ошибка: переполнение массива (максимум %d отсчетов)\n", max_n);
                fclose(fp);
                return -1;
            }
            idx = n;
            times[idx] = t;
            counts[idx] = 0;
            n++;
        }

        if (save_value(name, znach, idx, iop, srv, ram) != 0) {
            fclose(fp);
            return -1;
        }
        counts[idx]++;
    }

    if (rc != EOF) {
        printf("Ошибка: некорректная запись в файле %s\n", file);
        fclose(fp);
        return -1;
    }

    fclose(fp);

    if (n == 0) {
        printf("Ошибка: файл %s пуст\n", file);
        return -1;
    }

    for (i = 0; i < n; i++) {
        if (counts[i] != 3) {
            printf("Ошибка: для времени %d неполный набор компонентов\n", times[i]);
            return -1;
        }
    }

    return n;
}

Oneres_t empty_res(int time) {
    Oneres_t res;

    res.time = time;
    res.iop.q = 0.0f;
    res.iop.status = 0;
    res.iop.trend = 0;
    res.iop.err = 0;
    res.srv = res.iop;
    res.ram = res.iop;
    res.incident = 0;
    res.inc.time = time;
    res.inc.type = 0;
    res.inc.value = 0.0f;
    res.inc.count = 0;
    res.inc.duration = 0;

    return res;
}


float calc_mean(const float a[], int n){
    int i;
    float s = 0.0f;

    if (n <= 0) return 0.0f;

    for (i = 0; i < n; i++){
        s =s+ a[i];
    }
    return s/n;
}

float calc_min(const float a[], int n){
    int i;
    float m;

    if (n <= 0) return 0.0f;

    m = a[0];
    for (i=1; i<n; i++){
        if (a[i] < m){
            m = a[i];
        }
    }
    return m;
}

float calc_max(const float a[], int n){
    int i;
    float m;

    if (n <= 0) return 0.0f;

    m = a[0];
    for (i=1; i<n; i++){
        if (a[i] > m){
            m = a[i];
        }
    }
    return m;
}

float calc_range(const float a[], int n){
    if (n <= 0) return 0.0f;
    return calc_max(a, n) - calc_min(a, n);
}

float calc_cv(const float a[], int n){
    int i;
    float sr, d, sig;
    float s = 0.0f;

    if (n <= 0) return 0.0f;

    sr = calc_mean(a, n);
    if (fabsf(sr) < 1e-6f) return 0.0f;

    for (i = 0; i < n; i++){
        d = a[i] - sr;
        s = s + d * d;
    }
    sig = sqrtf(s/n);
    return sig / fabsf(sr);
}

void compare_interval_parts(const char name[], const float a[], int n){
    int half = n / 2;
    float m1, m2;

    if (n < 2){
        printf("%s: мало данных\n", name);
        return;
    }

    m1 = calc_mean(a, half);
    m2 = calc_mean(a + half, n - half);
    printf("%s: 1-я пол. = %.2f | 2-я пол. = %.2f | сдвиг = %+.2f\n",
           name, m1, m2, m2 - m1);
}

void compare_components(const float iop[], const float srv[], const float ram[], int n){
    const char *names[3] = {"IOP", "SRV", "RAM"};
    float means[3];
    float cvs[3];
    int i, top_m = 0, top_cv = 0;

    if (n <= 0) return;

    means[0] = calc_mean(iop, n);
    means[1] = calc_mean(srv, n);
    means[2] = calc_mean(ram, n);

    cvs[0] = calc_cv(iop, n);
    cvs[1] = calc_cv(srv, n);
    cvs[2] = calc_cv(ram, n);

    for (i = 1; i < 3; i++){
        if (means[i] > means[top_m]) top_m = i;
        if (cvs[i] > cvs[top_cv]) top_cv = i;
    }

    printf("Макс. среднее: %s (%.2f)\n", names[top_m], means[top_m]);
    printf("Макс. разброс (CV): %s (%.1f%%)\n\n", names[top_cv], cvs[top_cv] * 100.0f);
}

void print_stats_report(const float iop[], const float srv[], const float ram[], int n){
    printf("\n--- Статистика ---\n");
    printf("IOP: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(iop, n), calc_min(iop, n), calc_max(iop, n), calc_range(iop, n), calc_cv(iop, n));
    printf("SRV: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(srv, n), calc_min(srv, n), calc_max(srv, n), calc_range(srv, n), calc_cv(srv, n));
    printf("RAM: ср=%.2f min=%.2f max=%.2f размах=%.2f CV=%.3f\n",
           calc_mean(ram, n), calc_min(ram, n), calc_max(ram, n), calc_range(ram, n), calc_cv(ram, n));

    printf("\n--- Половины интервала ---\n");
    compare_interval_parts("IOP", iop, n);
    compare_interval_parts("SRV", srv, n);
    compare_interval_parts("RAM", ram, n);

    printf("\n--- Сравнение компонентов ---\n");
    compare_components(iop, srv, ram, n);
}