/* The events and tasks, and on which days they are.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCAL.H"

EVENT **events;
int nevents, altered;
static int room;
const char *const kind_name[8] = { "Personal", "Work", "Birthday", "Holiday", "Travel", "Health", "School", "Other" };

EVENT *event_new(void)
{
    static int n;
    EVENT *e = calloc(1, sizeof *e);
    if (e)
    {
        e->until = DATE_NONE;
        e->time = -1;
        e->length = 1;
        e->each = 1;
        e->alarm = -1;
        e->prio = 1;
        sprintf(e->uid, "%ld-%ld-%d@fcal", date_today(), time_now(), ++n);
    }
    return e;
}

int event_add(EVENT *e)
{
    if (nevents == room)
    {
        EVENT **p = realloc(events, (room + 50) * sizeof *p);
        if (!p)
        {
            return 0;
        }
        events = p;
        room += 50;
    }
    events[nevents++] = e;
    return 1;
}

void event_remove(EVENT *e)
{
    int i;
    for (i = 0; i < nevents && events[i] != e; i++)
    {
    }
    if (i < nevents)
    {
        nevents--;
        memmove(events + i, events + i + 1, (nevents - i) * sizeof *events);
        free(e);
    }
}

void events_clear(void)
{
    while (nevents)
    {
        free(events[--nevents]);
    }
}

/* ---- when ---- */

int event_begins(const EVENT *e, long day)
{
    int y, m, d, y0, m0, d0, i;
    long n = day - e->day;
    if (e->task || n < 0 || (e->until != DATE_NONE && day > e->until))
    {
        return 0;
    }
    if (n)
    {
        switch (e->again)
        {
            case DAILY:
                if (n % e->each)
                {
                    return 0;
                }
                break;
            case WEEKLY:
                if (n % (7L * e->each))
                {
                    return 0;
                }
                break;
            case MONTHLY:
            case YEARLY:
                if (n < 28)
                {
                    return 0;
                }
                date_split(day, &y, &m, &d);
                date_split(e->day, &y0, &m0, &d0);
                if (d != d0 && !(d < d0 && d == date_month_length(y, m)))       /* the 31st is the 30th in some months */
                {
                    return 0;
                }
                if (((y - y0) * 12 + m - m0) % (e->again == YEARLY ? 12 * e->each : e->each))
                {
                    return 0;
                }
                break;
            default:
                return 0;
        }
    }
    for (i = 0; i < e->nskip; i++)
    {
        if (e->skip[i] == day)
        {
            return 0;
        }
    }
    return 1;
}

int event_is_on(const EVENT *e, long day)
{
    int i, n = e->time < 0 ? e->length : 1;
    if (e->again == NEVER)
    {
        return !e->task && day >= e->day && day < e->day + n;
    }
    for (i = 0; i < n; i++)
    {
        if (event_begins(e, day - i))
        {
            return 1;
        }
    }
    return 0;
}

static int by_time(const void *a, const void *b)
{
    const EVENT *x = *(EVENT *const *)a, *y = *(EVENT *const *)b;
    return x->time != y->time ? x->time - y->time : stricmp(x->what, y->what);
}

int events_of(long day, EVENT **list, int most)
{
    int i, n = 0;
    for (i = 0; i < nevents && n < most; i++)
    {
        if (event_is_on(events[i], day))
        {
            list[n++] = events[i];
        }
    }
    if (n > 1)
    {
        qsort(list, n, sizeof *list, by_time);
    }
    return n;
}

long event_next(const EVENT *e, long from)
{
    long d, end = from + 3660;
    if (e->task)
    {
        return DATE_NONE;
    }
    if (from <= e->day && !e->nskip)
    {
        return e->day;
    }
    if (e->again == NEVER)
    {
        return from <= e->day ? e->day : DATE_NONE;
    }
    if (e->until != DATE_NONE && end > e->until)
    {
        end = e->until;
    }
    for (d = from < e->day ? e->day : from; d <= end; d++)
    {
        if (event_begins(e, d))
        {
            return d;
        }
    }
    return DATE_NONE;
}

/* ---- times ---- */

char *time_text(int n, char *b)
{
    sprintf(b, "%02d:%02d", n / 60 % 24, n % 60);
    return b;
}

/* 14:05, 14.05, 1405, 14, 2pm */
int time_parse(const char *s)
{
    char *q;
    long h, m = 0;
    while (*s == ' ')
    {
        s++;
    }
    if (!isdigit(*s))
    {
        return -1;
    }
    h = strtol(s, &q, 10);
    if ((*q == ':' || *q == '.') && isdigit(q[1]))
    {
        m = strtol(q + 1, &q, 10);
    }
    else if (h > 99)
    {
        m = h % 100;
        h /= 100;
    }
    while (*q == ' ')
    {
        q++;
    }
    if (toupper(*q) == 'P' && h < 12)
    {
        h += 12;
    }
    else if (toupper(*q) == 'A' && h == 12)
    {
        h = 0;
    }
    return h > 24 || m > 59 || h * 60 + m > 1440 ? -1 : (int)(h * 60 + m);
}

char *event_time(const EVENT *e, char *b)
{
    char t[8];
    *b = 0;
    if (e->time >= 0)
    {
        time_text(e->time, b);
        if (e->length)
        {
            strcat(b, "-");
            strcat(b, time_text(e->time + e->length, t));
        }
    }
    return b;
}

int event_color(const EVENT *e)
{
    static const char c[8] = { BLUE, BLACK, MAGENTA, RED, DARK_CYAN, DARK_GREEN, DARK_BLUE, DARK_GREY };
    return c[e->kind & 7];
}
