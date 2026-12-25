/* The port for scripts, "FCAL": what other programs can ask for, through STREX. A day is 2026-12-24, 24.12.2026 or TODAY, a time 14:30.
 *   SHOW day                                   goes there          VIEW MONTH|WEEK|AGENDA|TASKS
 *   ADD day time minutes text                  an event; time -: all day, and then minutes is how many days. Tells its number
 *   ADDTASK day|- text                         a task
 *   LIST day [day]                             the events of these days: number, day, time, text, a line each
 *   TASKS                                      those that are not done: number, day, text       DONE number
 *   GETEVENT number                            what, where, day, time, length in minutes, kind, notes: a line each
 *   SETEVENT number WHAT|WHERE|NOTE|KIND|AGAIN|ALARM value      AGAIN NEVER|DAILY|WEEKLY|MONTHLY|YEARLY, ALARM minutes or -1
 *   DELETE number       FIND text              like LIST
 *   IMPORT path         EXPORT path            .ICS or .CSV
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCAL.H"
#include <strex.h>

static char *out;
static long used, room;

static void add(const char *s)
{
    long n = strlen(s);
    if (used + n + 2 > room)
    {
        char *q = realloc(out, room = (room + n) * 3 / 2 + 400);
        if (!q)
        {
            return;
        }
        out = q;
    }
    if (used)
    {
        out[used++] = '\n';
    }
    strcpy(out + used, s);
    used += n;
}

static long given(void)
{
    strex_result(out ? out : "");
    free(out);
    out = NULL;
    used = room = 0;
    return STREX_OK;
}

static char *word(char **p)
{
    char *w = *p;
    while (*w == ' ')
    {
        w++;
    }
    *p = w + strcspn(w, " ");
    if (**p)
    {
        *(*p)++ = 0;
    }
    return w;
}

static long day_of(const char *s)
{
    return !stricmp(s, "TODAY") ? date_today() : date_parse(s);
}

static int number_of(const EVENT *e)
{
    int i;
    for (i = 0; i < nevents && events[i] != e; i++)
    {
    }
    return i + 1;
}

static void row(EVENT *e, long day)
{
    char b[200], d[20], t[16];
    if (e->task)
    {
        sprintf(b, "%d %s %s", number_of(e), e->day == DATE_NONE ? "-" : date_format(e->day, "%y-%m-%D", d, 20), e->what);
    }
    else
    {
        event_time(e, t);
        sprintf(b, "%d %s %s %s", number_of(e), date_format(day, "%y-%m-%D", d, 20), *t ? t : "-", e->what);
    }
    add(b);
}

static int is(const char *a, const char *b)
{
    return !stricmp(a, b);
}

static long command(char *cmd, char *arg)
{
    static const char *const often[] = { "NEVER", "DAILY", "WEEKLY", "MONTHLY", "YEARLY" };
    EVENT *e, *list[60];
    long d, to, size;
    int i, n;
    char *w, *b, t[20];
    if (is(cmd, "SHOW"))
    {
        d = day_of(arg);
        if (d == DATE_NONE)
        {
            return strex_fail("This is not a day.");
        }
        show_day(d);
        return STREX_OK;
    }
    if (is(cmd, "VIEW"))
    {
        FORM *f = is(arg, "MONTH") ? &frm_month : is(arg, "WEEK") ? &frm_week : is(arg, "AGENDA") ? &frm_agenda : is(arg, "TASKS") ? &frm_tasks : NULL;
        if (!f)
        {
            return strex_fail("MONTH, WEEK, AGENDA or TASKS is expected.");
        }
        found_only = 0;
        open_view(f);
        return STREX_OK;
    }
    if (is(cmd, "ADD") || is(cmd, "ADDTASK"))
    {
        int task = cmd[3] != 0;
        w = word(&arg);
        d = day_of(w);
        if (d == DATE_NONE && !(task && is(w, "-")))
        {
            return strex_fail("This is not a day.");
        }
        e = event_new();
        if (!e)
        {
            return strex_fail("There is not enough memory.");
        }
        e->day = d;
        e->task = task;
        if (!task)
        {
            w = word(&arg);
            e->time = is(w, "-") ? -1 : time_parse(w);
            e->length = atoi(word(&arg));
            if (e->time < 0 && (!is(w, "-") || e->length < 1))
            {
                free(e);
                return strex_fail("A time, or - and a number of days, is expected.");
            }
        }
        sprintf(e->what, "%.59s", arg);
        if (!*e->what || !event_add(e))
        {
            free(e);
            return strex_fail("There is no text.");
        }
        changed();
        sprintf(t, "%d", nevents);
        strex_result(t);
        return STREX_OK;
    }
    if (is(cmd, "LIST"))
    {
        d = day_of(word(&arg));
        to = *arg ? day_of(arg) : d;
        if (d == DATE_NONE || to == DATE_NONE)
        {
            return strex_fail("This is not a day.");
        }
        for (; d <= to; d++)
        {
            n = events_of(d, list, 60);
            for (i = 0; i < n; i++)
            {
                row(list[i], d);
            }
        }
        return given();
    }
    if (is(cmd, "TASKS"))
    {
        for (i = 0; i < nevents; i++)
        {
            if (events[i]->task && !events[i]->done)
            {
                row(events[i], 0);
            }
        }
        return given();
    }
    if (is(cmd, "FIND"))
    {
        n = strlen(arg);
        for (i = 0; i < nevents; i++)
        {
            for (b = events[i]->what; *b; b++)
            {
                if (!strnicmp(b, arg, n))
                {
                    d = event_next(events[i], date_today());
                    row(events[i], d == DATE_NONE ? events[i]->day : d);
                    break;
                }
            }
        }
        return given();
    }
    if (is(cmd, "IMPORT"))
    {
        n = ics_load(arg, 1);
        if (n < 0)
        {
            return strex_fail("This is not a calendar file.");
        }
        changed();
        sprintf(t, "%d", n);
        strex_result(t);
        return STREX_OK;
    }
    if (is(cmd, "EXPORT"))
    {
        w = strrchr(arg, '.');
        if (w && is(w, ".CSV"))
        {
            b = csv_write(date_today() - 365, date_today() + 365, &size);
            n = b && file_write(arg, b, size);
            free(b);
        }
        else
        {
            n = ics_save(arg);
        }
        return n ? STREX_OK : strex_fail("The file can't be written.");
    }
    if (!is(cmd, "GETEVENT") && !is(cmd, "SETEVENT") && !is(cmd, "DELETE") && !is(cmd, "DONE"))
    {
        return STREX_UNKNOWN;
    }
    i = atoi(word(&arg)) - 1;
    if (i < 0 || i >= nevents)
    {
        return strex_fail("There is no such event.");
    }
    e = events[i];
    if (is(cmd, "DELETE"))
    {
        event_remove(e);
    }
    else if (is(cmd, "DONE"))
    {
        e->done = 1;
    }
    else if (is(cmd, "GETEVENT"))
    {
        char v[40];
        add(e->what);
        add(e->where);
        add(e->day == DATE_NONE ? "-" : date_format(e->day, "%y-%m-%D", t, 20));
        add(e->time < 0 ? "-" : time_text(e->time, t));
        sprintf(v, "%d", e->length);
        add(v);
        add(kind_name[e->kind & 7]);
        add(e->note);
        return given();
    }
    else
    {
        w = word(&arg);
        if (is(w, "WHAT"))
        {
            sprintf(e->what, "%.59s", arg);
        }
        else if (is(w, "WHERE"))
        {
            sprintf(e->where, "%.39s", arg);
        }
        else if (is(w, "NOTE"))
        {
            sprintf(e->note, "%.156s", arg);
        }
        else if (is(w, "ALARM"))
        {
            e->alarm = atoi(arg);
        }
        else if (is(w, "KIND") || is(w, "AGAIN"))
        {
            int most = is(w, "KIND") ? 8 : 5;
            for (n = 0; n < most && !is(arg, most == 8 ? kind_name[n] : often[n]); n++)
            {
            }
            if (n == most)
            {
                return strex_fail("There is no such kind.");
            }
            if (most == 8)
            {
                e->kind = n;
            }
            else
            {
                e->again = n;
            }
        }
        else
        {
            return strex_fail("WHAT, WHERE, NOTE, KIND, AGAIN or ALARM is expected.");
        }
    }
    changed();
    return STREX_OK;
}

void port_open(void)
{
    strex_open("FCAL", command);
}
