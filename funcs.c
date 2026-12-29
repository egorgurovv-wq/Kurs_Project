#include <stdio.h>
#include <math.h>
#include <string.h>
#include "KP.h"

int find_time(const int times[], int n, int t) {
    int i;
    for (i = 0; i < n; i++) {
        if (times[i] == t) {
            return i;
        }
    }
    return -1;
}

int read_file(const char fname[], float iop[], float srv[], float ram[], int times[], int max_n) {
    FILE *fp;
    float val;
    int t;
    char name[32];
    int has_iop[N], has_srv[N], has_ram[N];
    int n = 0;
    int idx, i, rc;

    if (max_n <= 0 || max_n > N) {
        return -5;
    }

    fp = fopen(fname, "r");
    if (fp == NULL) {
        return -1;
    }

    while ((rc = fscanf(fp, "%f %d %31s", &val, &t, name)) == 3) {
        idx = find_time(times, n, t);
        if (idx == -1) {
            if (n >= max_n) {
                fclose(fp);
                return -5;
            }
            idx = n;
            times[idx] = t;
            has_iop[idx] = 0;
            has_srv[idx] = 0;
            has_ram[idx] = 0;
            n++;
        }
                if (strcmp(name, "IOP") == 0) {
            if (has_iop[idx]) {
                fclose(fp);
                return -7;
            }
            iop[idx] = val;
            has_iop[idx] = 1;
        } else if (strcmp(name, "SRV") == 0) {
            if (has_srv[idx]) {
                fclose(fp);
                return -7;
            }
            srv[idx] = val;
            has_srv[idx] = 1;
        } else if (strcmp(name, "RAM") == 0) {
            if (has_ram[idx]) {
                fclose(fp);
                return -7;
            }
            ram[idx] = val;
            has_ram[idx] = 1;
        } else {
            fclose(fp);
            return -4;
        }
    }

    if (rc != EOF) {
        fclose(fp);
        return -3;
    }
    fclose(fp);

    if (n == 0) {
        return -2;
    }

    for (i = 0; i < n; i++) {
        if (!has_iop[i] || !has_srv[i] || !has_ram[i]) {
            return -6;
        }
    }
    return n;
}

Qres_t calc_Q(float cur, float prev) {
    Qres_t res = {0.0f, 0};

    if (prev == 0.0f) {
        res.err = 1;
        return res;
    }
    res.q = (cur - prev) / prev;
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
    }
    return 0;
}

int check_incident(int iop_t, int srv_t, int ram_t) {
    int q_up = (iop_t == 1 || srv_t == 1 || ram_t == 1);
    int q_fall = (iop_t == -1 || srv_t == -1 || ram_t == -1);
    return q_up && q_fall;
}

Compres_t calc_comp(float cur, float prev, float l) {
    Compres_t comp;
    Qres_t res = calc_Q(cur, prev);

    comp.q = res.q;
    comp.err = res.err;
    if (comp.err == 0) {
        comp.status = check_Q(comp.q, l);
    } else {
        comp.status = 0;
    }
    comp.trend = get_trend(comp.q, comp.err);
    return comp;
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

Oneres_t analyze_one(const float iop[], const float srv[], const float ram[], int i, int t, int k, float l) {
    Oneres_t one;
    float max_q;
    int active = 0;

    one.time = t;
    one.iop = calc_comp(iop[i], iop[i - k], l);
    one.srv = calc_comp(srv[i], srv[i - k], l);
    one.ram = calc_comp(ram[i], ram[i - k], l);
    one.incident = check_incident(one.iop.trend, one.srv.trend, one.ram.trend);

    max_q = fabsf(one.iop.q);
    if (fabsf(one.srv.q) > max_q) {
        max_q = fabsf(one.srv.q);
    }
    if (fabsf(one.ram.q) > max_q) {
        max_q = fabsf(one.ram.q);
    }

    if (one.iop.trend != 0) {
        active++;
    }
    if (one.srv.trend != 0) {
        active++;
    }
    if (one.ram.trend != 0) {
        active++;
    }

    one.inc.time = t;
    if (one.incident) {
        one.inc.type = 1;
        one.inc.value = max_q;
        one.inc.count = active;
        one.inc.duration = 1;
    } else {
        one.inc.type = 0;
        one.inc.value = 0.0f;
        one.inc.count = 0;
        one.inc.duration = 0;
    }
    return one;
}

void analyze_all(const float iop[], const float srv[], const float ram[], const int times[], int n, int k, float l, Oneres_t res[]) {
    int i;

    for (i = 0; i < n; i++) {
        if (i < k || k <= 0) {
            res[i] = empty_res(times[i]);
        } else {
            res[i] = analyze_one(iop, srv, ram, i, times[i], k, l);
            if (res[i].incident && i > k && res[i - 1].incident) {
                res[i].inc.duration = res[i - 1].inc.duration + 1;
            }
        }
    }
}

float calc_mean(const float a[], int n) {
    int i;
    float s = 0.0f;

    if (n <= 0) {
        return 0.0f;
    }
    for (i = 0; i < n; i++) {
        s = s + a[i];
    }
    return s / n;
}

float calc_min(const float a[], int n) {
    int i;
    float m;

    if (n <= 0) {
        return 0.0f;
    }
    m = a[0];
    for (i = 1; i < n; i++) {
        if (a[i] < m) {
            m = a[i];
        }
    }
    return m;
}

float calc_max(const float a[], int n) {
    int i;
    float m;

    if (n <= 0) {
        return 0.0f;
    }
    m = a[0];
    for (i = 1; i < n; i++) {
        if (a[i] > m) {
            m = a[i];
        }
    }
    return m;
}

float calc_range(const float a[], int n) {
    if (n <= 0) {
        return 0.0f;
    }
    return calc_max(a, n) - calc_min(a, n);
}

float calc_cv(const float a[], int n) {
    int i;
    float sr, d, sig;
    float s = 0.0f;

    if (n <= 0) {
        return 0.0f;
    }
    sr = calc_mean(a, n);
    if (fabsf(sr) < 1e-6f) {
        return 0.0f;
    }
    for (i = 0; i < n; i++) {
        d = a[i] - sr;
        s = s + d * d;
    }
    sig = sqrtf(s / n);
    return sig / fabsf(sr);
}
