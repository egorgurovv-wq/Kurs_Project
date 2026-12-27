#ifndef KP_H
#define KP_H

#define K 2
#define N 100
#define L 2.0f
#define D 25.0f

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

// Чтение файла возвращает число отсчетов или код ошибки (max_n <= N):
// -1 файл не открылся, -2 пустой, -3 ошибка формата,
// -4 неизвестный компонент, -5 переполнение, -6 неполный отсчет
int find_time(const int times[], int n, int t);
int read_file(const char fname[], float iop[], float srv[], float ram[], int times[], int max_n);

Qres_t calc_Q(float cur, float prev);
int check_Q(float q, float l);
int get_trend(float q, int err);
int check_incident(int iop_t, int srv_t, int ram_t);
Compres_t calc_comp(float cur, float prev, float l);
Oneres_t empty_res(int time);
Oneres_t analyze_one(const float iop[], const float srv[], const float ram[], int i, int t, int k, float l);
void analyze_all(const float iop[], const float srv[], const float ram[], const int times[], int n, int k, float l, Oneres_t res[]);

float calc_mean(const float a[], int n);
float calc_min(const float a[], int n);
float calc_max(const float a[], int n);
float calc_range(const float a[], int n);
float calc_cv(const float a[], int n);

void print_comp(const char name[], float q, int status, int trend, int err);
void print_report(const Oneres_t res[], int n, int k);
void print_incidents(const Oneres_t res[], int n, int k);
void print_parts(const char name[], const float a[], int n);
void print_stats(const float iop[], const float srv[], const float ram[], int n);

#endif
