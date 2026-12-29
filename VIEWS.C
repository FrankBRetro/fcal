/* The windows: month, week, agenda and tasks; and the dialogs.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCAL.H"
#include <contact.h>

long today;
int new_time = 540;                             /* what a new event begins with: 9:00, or the hour that was clicked */
char find_what[40];
int found_only;                                 /* the agenda shows what was found, not the next weeks */
static int all_tasks;

static int upper_in(const char *in, const char *what)
{
    int n = strlen(what);
    for (; *in; in++)
    {
        if (!strnicmp(in, what, n))
        {
            return 1;
        }
    }
    return 0;
}

/* ---- the month ---- */

static void line_again(void)
{
    EVENT *list[12];
    char b[200], t[16];
    int i, n = events_of(today, list, 12);
    date_format(today, "%A %d %B: ", b, 60);
    for (i = 0; i < n && strlen(b) < 110; i++)
    {
        event_time(list[i], t);
        sprintf(b + strlen(b), "%s%s%s%s", i ? ", " : "", t, *t ? " " : "", list[i]->what);
    }
    if (!n)
    {
        strcat(b, "nothing");
    }
    ctl_set_text(&month_line, b);
}

static long month_noted = -1;                   /* the month whose entries the days have */

static void month_again(void)
{
    EVENT *list[12];
    char b[80];
    long d, first = calendar_shown(&month_days) - 6;
    int i, n;
    month_noted = calendar_shown(&month_days);
    calendar_clear(&month_days, DATE_NONE);
    for (d = first; d < first + 48 && nevents; d++)
    {
        n = events_of(d, list, 12);
        for (i = 0; i < n; i++)
        {
            *b = 0;
            if (list[i]->time >= 0)
            {
                time_text(list[i]->time, b);
                strcat(b, " ");
            }
            strcat(b, list[i]->what);
            calendar_note(&month_days, d, b, event_color(list[i]));
        }
    }
    ctl_redraw(&month_days);
    line_again();
}

void on_day(FORM *f, CONTROL *c)
{
    (void)f;
    today = ctl_value(c);
    if (month_noted != calendar_shown(c))
    {
        month_again();
    }
    else
    {
        line_again();
    }
    if (frm_week.win)
    {
        show_all();
    }
}

void on_day_open(FORM *f, CONTROL *c)
{
    EVENT *list[2];
    (void)f;
    today = ctl_value(c);
    new_time = 540;
    if (events_of(today, list, 2) == 1)
    {
        event_edit(list[0], today);
    }
    else if (events_of(today, list, 2) > 1)
    {
        found_only = 0;
        open_view(&frm_agenda);
    }
    else
    {
        event_edit(NULL, today);
    }
}

/* ---- the week ---- a line for each hour, and one for what lasts all day */

static long monday(void)
{
    return today - date_weekday(today);
}

static EVENT *in_cell(int row, int col, int *more, int *goes_on)
{
    EVENT *list[30];
    int i, n = events_of(monday() + col, list, 30), k = 0;
    EVENT *e = NULL;
    *goes_on = 0;
    for (i = 0; i < n; i++)
    {
        EVENT *q = list[i];
        int from = q->time / 60 + 1, to = (q->time + (q->length ? q->length : 1) - 1) / 60 + 1;
        if (q->time < 0 ? row == 0 : row >= from && row <= to)
        {
            if (!e)
            {
                e = q;
                *goes_on = q->time >= 0 && row > from;
            }
            k++;
        }
    }
    *more = k - 1;
    return e;
}

static void hour_cell(CONTROL *c, int row, int col, GRIDCELL *g)
{
    int more, goes_on;
    EVENT *e;
    (void)c;
    if (row < 0 && col < 0)
    {
        return;
    }
    if (row < 0)
    {
        long d = monday() + col;
        date_format(d, "%a %d", g->text, 20);
        g->color = d == date_today() ? RED : BLACK;
        return;
    }
    if (col < 0)
    {
        if (row)
        {
            time_text((row - 1) * 60, g->text);
        }
        else
        {
            strcpy(g->text, "Day");
        }
        return;
    }
    e = in_cell(row, col, &more, &goes_on);
    if (e)
    {
        if (!goes_on)
        {
            sprintf(g->text, more > 0 ? "%.60s +%d" : "%.60s", e->what, more);
        }
        else if (app_colours < 16)
        {
            strcpy(g->text, "|");
        }
        if (app_colours >= 16)
        {
            g->paper = event_color(e) == BLUE ? CYAN : event_color(e);
            g->color = g->paper == CYAN || g->paper == MAGENTA ? BLACK : WHITE;
        }
    }
}

static void week_again(void)
{
    char b[80], t[30];
    if (frm_week.win)
    {
        grid_source(&week_hours, hour_cell, NULL);
        grid_set_width(&week_hours, -1, 5);
        date_format(monday(), "Week %W: %d %B", b, 50);
        strcat(b, date_format(monday() + 6, " to %d %B %y", t, 30));
        form_title(&frm_week, b);
        ctl_redraw(&week_hours);
    }
}

void on_week_cell(FORM *f, CONTROL *c)
{
    int row, col;
    (void)f;
    grid_where(c, &row, &col);
    if (monday() + col != today)
    {
        today = monday() + col;
        ctl_set(&month_days, today);
        line_again();
    }
    new_time = row ? (row - 1) * 60 : -1;
}

void on_week_open(FORM *f, CONTROL *c)
{
    int row, col, more, goes_on;
    EVENT *e;
    (void)f;
    grid_where(c, &row, &col);
    e = in_cell(row, col, &more, &goes_on);
    event_edit(e, monday() + col);
}

void on_week_bar(FORM *f, CONTROL *c)
{
    int i = ctl_value(c);
    if (i == 4)
    {
        m_new(f, c);
        return;
    }
    show_day(i == 2 ? date_today() : today + (i ? 7 : -7));
}

/* ---- the agenda ---- the next eight weeks, or all that was found */

static void agenda_row(EVENT *e, long day)
{
    char b[260], d[30], t[16];
    int i = -1;
    date_format(day, "%a %d %b %y", d, 30);
    sprintf(b, "%s\t%s\t%s\t%s", d, event_time(e, t), e->what, e->where);
    i = table_add(&agenda_list, b, event_color(e), day);
    (void)i;
}

static EVENT *row_event[400];
static int nrow;

static void agenda_again(void)
{
    EVENT *list[40];
    long d;
    int i, n;
    char b[70];
    if (!frm_agenda.win)
    {
        return;
    }
    table_clear(&agenda_list);
    nrow = 0;
    if (found_only)
    {
        for (i = 0; i < nevents && nrow < 400; i++)
        {
            EVENT *e = events[i];
            if (!e->task && (upper_in(e->what, find_what) || upper_in(e->where, find_what) || upper_in(e->note, find_what)))
            {
                d = event_next(e, date_today());
                agenda_row(e, d == DATE_NONE ? e->day : d);
                row_event[nrow++] = e;
            }
        }
        sprintf(b, "Found: %.40s", find_what);
    }
    else
    {
        for (d = today; d < today + 56 && nrow < 360; d++)
        {
            n = events_of(d, list, 40);
            for (i = 0; i < n; i++)
            {
                if (d == today || event_begins(list[i], d))
                {
                    agenda_row(list[i], d);
                    row_event[nrow++] = list[i];
                }
            }
        }
        date_format(today, "Agenda from %d %B %y", b, 60);
    }
    form_title(&frm_agenda, b);
    if (!nrow)
    {
        table_add(&agenda_list, found_only ? "Nothing was found" : "Nothing in the next eight weeks", 0, 0);
    }
    else
    {
        ctl_set(&agenda_list, 0);
    }
    ctl_redraw(&agenda_list);
}

void on_agenda_open(FORM *f, CONTROL *c)
{
    int i = ctl_value(c);
    (void)f;
    if (i >= 0 && i < nrow)
    {
        event_edit(row_event[i], table_tag(c, i));
    }
}

/* ---- the tasks ---- */

static int by_hurry(const void *a, const void *b)
{
    const EVENT *x = *(EVENT *const *)a, *y = *(EVENT *const *)b;
    long d;
    if (x->done != y->done)
    {
        return x->done - y->done;
    }
    if (x->day != y->day)
    {
        d = x->day == DATE_NONE ? 1 : y->day == DATE_NONE ? -1 : x->day - y->day;
        return d < 0 ? -1 : 1;
    }
    return x->prio != y->prio ? x->prio - y->prio : stricmp(x->what, y->what);
}

static EVENT *task_row[200];
static int ntask;

static void tasks_again(void)
{
    static const char *const prio[] = { "High", "Normal", "Low" };
    int i;
    char b[120], d[20];
    if (!frm_tasks.win)
    {
        return;
    }
    for (ntask = i = 0; i < nevents && ntask < 200; i++)
    {
        if (events[i]->task && (all_tasks || !events[i]->done))
        {
            task_row[ntask++] = events[i];
        }
    }
    if (ntask > 1)
    {
        qsort(task_row, ntask, sizeof *task_row, by_hurry);
    }
    table_clear(&tasks_list);
    for (i = 0; i < ntask; i++)
    {
        EVENT *e = task_row[i];
        sprintf(b, "%s\t%s\t%s\t%s", e->done ? "x" : "", e->what, e->day == DATE_NONE ? "" : date_format(e->day, "%y-%m-%D", d, 20), prio[e->prio]);
        table_add(&tasks_list, b, e->done ? DARK_GREY : e->day != DATE_NONE && e->day < date_today() ? RED : e->prio == 0 ? BLUE : BLACK, i);
    }
    if (ntask)
    {
        ctl_set(&tasks_list, 0);
    }
    ctl_redraw(&tasks_list);
}

static EVENT *the_task(void)
{
    int i = ctl_value(&tasks_list);
    i = i < 0 ? -1 : (int)table_tag(&tasks_list, i);
    return i >= 0 && i < ntask ? task_row[i] : NULL;
}

void on_task_open(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (the_task())
    {
        task_edit(the_task());
    }
}

void on_tasks_bar(FORM *f, CONTROL *c)
{
    EVENT *e = the_task();
    int i = ctl_value(c);
    if (i == 0)
    {
        m_new_task(f, c);
    }
    else if (i == 5)
    {
        all_tasks = toolbar_down(c, 5);
        tasks_again();
    }
    else if (e && i == 1)
    {
        e->done = !e->done;
        changed();
    }
    else if (e && i == 2)
    {
        task_edit(e);
    }
    else if (e && i == 3)
    {
        delete_event(e, 0);
    }
}

/* ---- all of them ---- */

void show_all(void)
{
    month_again();
    week_again();
    agenda_again();
    tasks_again();
}

void show_day(long day)
{
    today = day;
    ctl_set(&month_days, day);
    calendar_show(&month_days, day);
    show_all();
}

void open_view(FORM *f)
{
    if (form_show(f))
    {
        if (f == &frm_week)
        {
            int col = date_weekday(today);
            grid_goto(&week_hours, 24, col);   /* the working day is what shows first */
            grid_goto(&week_hours, 9, col);
        }
        show_all();
    }
}

/* after a change: the file is written at once, so that nothing gets lost */
void changed(void)
{
    altered = 1;
    if (*cal_path && !store())
    {
        app_say("The calendar can't be written. Is the disk full or write-protected?");
    }
    show_all();
}

EVENT *chosen_event(long *day)
{
    FORM *f = form_top();
    EVENT *list[2];
    int i, more, goes_on, row, col;
    *day = today;
    if (f == &frm_tasks)
    {
        return the_task();
    }
    if (f == &frm_agenda)
    {
        i = ctl_value(&agenda_list);
        if (i < 0 || i >= nrow)
        {
            return NULL;
        }
        *day = table_tag(&agenda_list, i);
        return row_event[i];
    }
    if (f == &frm_week)
    {
        grid_where(&week_hours, &row, &col);
        *day = monday() + col;
        return in_cell(row, col, &more, &goes_on);
    }
    return events_of(today, list, 2) == 1 ? list[0] : NULL;
}

void delete_event(EVENT *e, long day)
{
    char b[120];
    int r;
    if (e->task || !e->again)
    {
        sprintf(b, "Delete \"%.50s\"?", e->what);
        if (app_yes(b))
        {
            event_remove(e);
            changed();
        }
        return;
    }
    sprintf(b, "[2][%.28s|comes again and again. Which|shall be deleted?][This|All|Cancel]", e->what);
    for (r = 4; b[r] != '|'; r++)               /* no brackets in an alert */
    {
        b[r] = b[r] == '[' ? '(' : b[r] == ']' ? ')' : b[r];
    }
    r = app_alert(1, b);
    if (r == 2)
    {
        event_remove(e);
        changed();
    }
    else if (r == 1)
    {
        while (day > e->day && !event_begins(e, day))
        {
            day--;
        }
        if (day == e->day)                      /* the first one: it begins with the next */
        {
            long next = event_next(e, day + 1);
            if (next == DATE_NONE)
            {
                event_remove(e);
            }
            else if (e->again <= WEEKLY)
            {
                e->day = next;
            }
            else if (e->nskip < SKIPS)
            {
                e->skip[e->nskip++] = day;
            }
        }
        else if (e->nskip < SKIPS)
        {
            e->skip[e->nskip++] = day;
        }
        else
        {
            app_say("Too many of these have been deleted already. Change until when it goes on, and make a new one.");
            return;
        }
        changed();
    }
}

/* ---- the dialogs ---- */

static const short alarms_[] = { -1, 0, 5, 15, 30, 60, 120, 1440, 2880, 10080 };
static EVENT *edited;
static int deleted;

void on_event_all(FORM *f, CONTROL *c)
{
    int all = ctl_value(&event_all);
    (void)f;
    (void)c;
    ctl_enable(&event_from, !all);
    ctl_enable(&event_to, !all);
    ctl_enable(&event_days, all);
}

void on_event_again(FORM *f, CONTROL *c)
{
    static const char *const each[] = { "each", "days: each", "weeks: each", "months: each", "years: each" };
    int i = ctl_value(&event_again);
    (void)f;
    (void)c;
    ctl_enable(&event_each, i > 0);
    ctl_enable(&event_until, i > 0);
    ctl_set_text(&event_l8, each[i < 0 ? 0 : i]);
}

void on_event_ok(FORM *f, CONTROL *c)
{
    EVENT *e = edited;
    int all = ctl_value(&event_all), from = time_parse(ctl_text(&event_from)), to = time_parse(ctl_text(&event_to)), i;
    long until = DATE_NONE;
    const char *s = ctl_text(&event_until);
    (void)c;
    if (!*ctl_text(&event_what))
    {
        app_say("What is it? Please write something in the first line.");
        return;
    }
    if (!all && from < 0)
    {
        app_say("When does it begin? A time looks like 14:30.");
        return;
    }
    if (ctl_value(&event_again) > 0 && *s && (until = date_parse(s)) == DATE_NONE)
    {
        app_say("The last day can't be read. It looks like 2026-12-24 or 24.12.2026.");
        return;
    }
    strcpy(e->what, ctl_text(&event_what));
    strcpy(e->where, ctl_text(&event_where));
    if (e->day != ctl_value(&event_day))
    {
        e->nskip = 0;
    }
    e->day = ctl_value(&event_day);
    e->time = all ? -1 : from;
    e->length = all ? ctl_value(&event_days) : to < 0 ? 0 : to >= from ? to - from : to + 1440 - from;
    e->again = ctl_value(&event_again) < 0 ? 0 : ctl_value(&event_again);
    e->each = ctl_value(&event_each);
    e->until = e->again ? until : DATE_NONE;
    i = ctl_value(&event_alarm);
    e->alarm = i < 0 ? -1 : alarms_[i];
    e->kind = ctl_value(&event_kind) < 0 ? 0 : ctl_value(&event_kind);
    sprintf(e->note, "%.78s%s%.78s", ctl_text(&event_note1), *ctl_text(&event_note2) ? "\n" : "", ctl_text(&event_note2));
    f->result = 1;
    form_close(f);
}

void on_event_delete(FORM *f, CONTROL *c)
{
    (void)c;
    deleted = 1;
    f->result = 0;
    form_close(f);
}

static void two_lines(const char *s, CONTROL *a, CONTROL *b)
{
    char t[170], *q;
    strcpy(t, s);
    q = strchr(t, '\n');
    if (!q && strlen(t) > 78)
    {
        for (q = t + 78; q > t + 40 && *q != ' '; q--)
        {
        }
        if (*q != ' ')
        {
            memmove(t + 79, t + 78, strlen(t + 78) + 1);
            q = t + 78;
        }
    }
    if (q)
    {
        *q++ = 0;
    }
    t[78] = 0;
    ctl_set_text(a, t);
    if (q)
    {
        char *n;
        while ((n = strchr(q, '\n')) != NULL)
        {
            *n = ' ';
        }
        if (strlen(q) > 78)
        {
            q[78] = 0;
        }
    }
    ctl_set_text(b, q ? q : "");
}

/* where somebody from FContact lives; the name goes to What if that is empty */
void on_event_address(FORM *f, CONTROL *c)
{
    char *t = contact_address(), *s, b[42];
    int n = 0;
    (void)f;
    (void)c;
    if (!t)
    {
        return;
    }
    s = t + strcspn(t, "\n");
    if (!*ctl_text(&event_what))
    {
        sprintf(b, "%.*s", s - t > 40 ? 40 : (int)(s - t), t);
        ctl_set_text(&event_what, b);
    }
    for (s += *s == '\n'; *s && n < 39; s++)
    {
        if (*s == '\n' && n < 38)
        {
            b[n++] = ',';
            b[n++] = ' ';
        }
        else if (*s != '\n')
        {
            b[n++] = *s;
        }
    }
    b[n] = 0;
    ctl_set_text(&event_where, b);
    free(t);
}

int event_edit(EVENT *old, long day)
{
    EVENT *e = old ? old : event_new();
    char b[20];
    int i, r;
    if (!e)
    {
        return 0;
    }
    if (old && old->task)
    {
        return task_edit(old);
    }
    if (!old)
    {
        e->day = day;
        e->time = new_time;
        e->length = new_time < 0 ? 1 : 60;
        e->alarm = new_time < 0 ? -1 : 15;
    }
    edited = e;
    deleted = 0;
    form_title(&frm_event, old ? "Event" : "New event");
    ctl_set_text(&event_what, e->what);
    ctl_set_text(&event_where, e->where);
    ctl_set(&event_day, e->day);
    ctl_set(&event_all, e->time < 0);
    ctl_set(&event_days, e->time < 0 ? e->length : 1);
    ctl_set_text(&event_from, time_text(e->time < 0 ? 540 : e->time, b));
    ctl_set_text(&event_to, time_text(e->time < 0 ? 600 : e->time + e->length, b));
    ctl_set(&event_again, e->again);
    ctl_set(&event_each, e->each);
    ctl_set_text(&event_until, e->until == DATE_NONE ? "" : date_format(e->until, "%y-%m-%D", b, 20));
    for (i = r = 0; i < 10; i++)
    {
        r = alarms_[i] <= e->alarm ? i : r;
    }
    ctl_set(&event_alarm, r);
    ctl_set(&event_kind, e->kind);
    two_lines(e->note, &event_note1, &event_note2);
    ctl_enable(&event_delete, old != NULL);
    on_event_all(NULL, NULL);
    on_event_again(NULL, NULL);
    r = form_modal(&frm_event);
    if (deleted && old)
    {
        delete_event(old, day);
        return 0;
    }
    if (!r || (!old && !event_add(e)))
    {
        if (!old)
        {
            free(e);
        }
        return 0;
    }
    if (!old)
    {
        show_day(e->day);
    }
    changed();
    return 1;
}

void on_task_ok(FORM *f, CONTROL *c)
{
    const char *s = ctl_text(&task_until);
    long d = DATE_NONE;
    (void)c;
    if (!*ctl_text(&task_what))
    {
        app_say("What is to be done? Please write something in the first line.");
        return;
    }
    if (*s && (d = date_parse(s)) == DATE_NONE)
    {
        app_say("The day can't be read. It looks like 2026-12-24 or 24.12.2026.");
        return;
    }
    strcpy(edited->what, ctl_text(&task_what));
    edited->day = d;
    edited->prio = ctl_value(&task_prio) < 0 ? 1 : ctl_value(&task_prio);
    edited->done = ctl_value(&task_done);
    sprintf(edited->note, "%.78s%s%.78s", ctl_text(&task_note1), *ctl_text(&task_note2) ? "\n" : "", ctl_text(&task_note2));
    f->result = 1;
    form_close(f);
}

int task_edit(EVENT *old)
{
    EVENT *e = old ? old : event_new();
    char b[20];
    if (!e)
    {
        return 0;
    }
    if (!old)
    {
        e->task = 1;
        e->day = DATE_NONE;
    }
    edited = e;
    form_title(&frm_task, old ? "Task" : "New task");
    ctl_set_text(&task_what, e->what);
    ctl_set_text(&task_until, e->day == DATE_NONE ? "" : date_format(e->day, "%y-%m-%D", b, 20));
    ctl_set(&task_prio, e->prio);
    ctl_set(&task_done, e->done);
    two_lines(e->note, &task_note1, &task_note2);
    if (!form_modal(&frm_task) || (!old && !event_add(e)))
    {
        if (!old)
        {
            free(e);
        }
        return 0;
    }
    changed();
    return 1;
}
