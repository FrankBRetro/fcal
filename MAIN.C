/* FCal: the start, the menus, and the reminders.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCAL.H"

/* ---- files ---- */

static void name_file(const char *path)
{
    char b[70];
    sprintf(cal_path, "%.139s", path);
    sprintf(b, "FCal - %.50s", file_name(path));
    form_title(&frm_month, b);
    set_setting_text("calendar", cal_path);
}

static int add_from(const char *path)
{
    char b[90];
    int n;
    graf_mouse(BUSYBEE, NULL);
    n = ics_load(path, 1);
    graf_mouse(ARROW, NULL);
    if (n < 0)
    {
        sprintf(b, "%.50s is not a calendar file (.ICS).", file_name(path));
        app_say(b);
        return 0;
    }
    if (n)
    {
        changed();
    }
    sprintf(b, n == 1 ? "%d entry was added or renewed." : "%d entries were added or renewed.", n);
    app_say(b);
    return n;
}

/* files that are dropped, or that other programs send */
void bring_in(const char *path)
{
    if (stricmp(path, cal_path))
    {
        add_from(path);
    }
}

void on_drop(FORM *f, CONTROL *c)
{
    const char *s = drop_text();
    char p[140], *t;
    (void)f;
    (void)c;
    if (*drop_kind() == '.')                    /* the calendar itself, as a text */
    {
        t = strdup(s);
        if (t && ics_read(t))
        {
            changed();
        }
        free(t);
        return;
    }
    while (*s)
    {
        int n = strcspn(s, "\n");
        if (n < 139)
        {
            sprintf(p, "%.*s", n, s);
            add_from(p);
        }
        s += n;
        s += *s == '\n';
    }
}

void m_open(FORM *f, CONTROL *c)
{
    char p[140];
    (void)f;
    (void)c;
    strcpy(p, cal_path);
    if (!file_pick(p, "Another calendar: one that is there, or a new name", "*.ICS") || !*file_name(p))
    {
        return;
    }
    if (!strchr(file_name(p), '.'))
    {
        strcat(p, ".ICS");
    }
    if (file_exists(p) && ics_load(p, 0) < 0)
    {
        app_say("This is not a calendar file.");
        ics_load(cal_path, 0);
        return;
    }
    if (!file_exists(p))
    {
        events_clear();
    }
    name_file(p);
    show_all();
}

void m_save(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    changed();
}

void m_import(FORM *f, CONTROL *c)
{
    static char p[140];
    (void)f;
    (void)c;
    if (file_pick(p, "Add the entries of a calendar file", "*.ICS") && *file_name(p))
    {
        add_from(p);
    }
}

void m_export(FORM *f, CONTROL *c)
{
    char p[140] = "", *b;
    long size;
    int ok;
    (void)f;
    (void)c;
    if (!file_pick(p, "Write .ICS for calendars, or .CSV for spreadsheets", "*.*") || !*file_name(p) || (file_exists(p) && !app_yes("This file is there already. Replace it?")))
    {
        return;
    }
    b = strrchr(p, '.');
    if (b && !stricmp(b, ".CSV"))
    {
        b = csv_write(date_today() - 365, date_today() + 365, &size);
        ok = b && file_write(p, b, size);
        free(b);
    }
    else
    {
        ok = ics_save(p);
    }
    if (!ok)
    {
        app_say("The file can't be written.");
    }
}

/* the month that is shown, as a table */
void m_sheet(FORM *f, CONTROL *c)
{
    char p[140], *b;
    long size, from = calendar_shown(&month_days);
    (void)f;
    (void)c;
    b = csv_write(from, date_add_months(from, 1) - 1, &size);
    clip_clear();
    if (!b || !file_write(clip_path("CSV", p), b, size))
    {
        app_say("There is no clipboard to put it in.");
    }
    else if (!share_open("FSHEET", p))
    {
        app_say("FSheet was not found in the folder of programs. The table is in the clipboard.");
    }
    free(b);
}

/* ---- the clipboard ---- */

void m_copy(FORM *f, CONTROL *c)
{
    long day, size;
    EVENT *e = chosen_event(&day);
    char *b, t[400], d[40], w[16];
    (void)f;
    (void)c;
    if (!e)
    {
        app_say("Choose an event first, in the week, the agenda or the tasks.");
        return;
    }
    if (!clip_clear())
    {
        app_say("There is no clipboard.");
        return;
    }
    b = ics_write(&e, 1, &size);
    if (b)
    {
        clip_put("ICS", b, size);
        free(b);
    }
    sprintf(t, "%s%s%s %s%s%s%s%s\r\n", e->task && e->day == DATE_NONE ? "" : date_format(day, "%a %d %B %y", d, 40), e->time < 0 ? "" : ", ", event_time(e, w), e->what, *e->where ? ", " : "", e->where, *e->note ? "\r\n" : "", e->note);
    clip_put("TXT", t, strlen(t));
}

void m_paste(FORM *f, CONTROL *c)
{
    char *b = clip_get("ICS", NULL);
    int was = nevents, n;
    (void)f;
    (void)c;
    if (b)
    {
        n = ics_read(b);
        if (n && nevents == was && n == 1)      /* the same one again: a copy of it on the chosen day */
        {
            char *t = clip_get("ICS", NULL), *u = t ? strstr(t, "\nUID:") : NULL;
            if (u)
            {
                memcpy(u + 1, "XID", 3);
                ics_read(t);
                if (nevents > was && !events[nevents - 1]->task)
                {
                    events[nevents - 1]->day = today;
                }
            }
            free(t);
        }
        changed();
        free(b);
    }
    else if ((b = clip_get("TXT", NULL)) != NULL && *b)     /* a text becomes a new event */
    {
        EVENT *e = event_new();
        if (e)
        {
            sprintf(e->what, "%.*s", (int)strcspn(b, "\r\n") > 59 ? 59 : (int)strcspn(b, "\r\n"), b);
            e->day = today;
            event_add(e);
            changed();
            event_edit(e, today);
        }
        free(b);
    }
}

/* ---- the menus ---- */

void m_close(FORM *f, CONTROL *c)
{
    FORM *t = form_top();
    (void)f;
    (void)c;
    if (t == &frm_month)
    {
        app_quit();
    }
    else if (t)
    {
        form_close(t);
    }
}

void m_quit(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    set_setting_number("week", frm_week.win != 0);
    set_setting_number("agenda", frm_agenda.win != 0 && !found_only);
    set_setting_number("tasks", frm_tasks.win != 0);
    app_quit();
}

void on_month_close(FORM *f, CONTROL *c)
{
    f->tag = -1;
    m_quit(f, c);
}

void m_new(FORM *f, CONTROL *c)
{
    if (form_top() != &frm_week)
    {
        new_time = 540;
    }
    (void)f;
    (void)c;
    event_edit(NULL, today);
}

void m_new_task(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!frm_tasks.win)
    {
        open_view(&frm_tasks);
    }
    task_edit(NULL);
}

void m_change(FORM *f, CONTROL *c)
{
    long day;
    EVENT *e = chosen_event(&day);
    (void)f;
    (void)c;
    if (e)
    {
        event_edit(e, day);
    }
    else
    {
        found_only = 0;
        open_view(&frm_agenda);                 /* there one can choose */
    }
}

void m_delete(FORM *f, CONTROL *c)
{
    long day;
    EVENT *e = chosen_event(&day);
    (void)f;
    (void)c;
    if (e)
    {
        delete_event(e, day);
    }
    else
    {
        app_say("Choose an event first, in the week, the agenda or the tasks.");
    }
}

void m_find(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (app_ask("Find events with:", find_what, 39) && *find_what)
    {
        found_only = 1;
        open_view(&frm_agenda);
    }
}

void m_today(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    show_day(date_today());
}

void m_goto(FORM *f, CONTROL *c)
{
    char b[12] = "";
    long d;
    (void)f;
    (void)c;
    if (app_ask("Go to which day? (24.12.2026 or 2026-12-24)", b, 11) && *b)
    {
        d = date_parse(b);
        if (d == DATE_NONE)
        {
            app_say("This is not a day.");
        }
        else
        {
            show_day(d);
        }
    }
}

void m_before(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    show_day(date_add_months(today, -1));
}

void m_after(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    show_day(date_add_months(today, 1));
}

void m_month(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    form_show(&frm_month);
}

void m_week(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    open_view(&frm_week);
}

void m_agenda(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    found_only = 0;
    open_view(&frm_agenda);
}

void m_tasks(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    open_view(&frm_tasks);
}

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_today, m_before, m_after, NULL, m_week, m_agenda, m_tasks, NULL, m_new, m_find };
    int i = ctl_value(c);
    if (i >= 0 && i < 10 && does[i])
    {
        does[i](f, c);
    }
}

void on_view_key(FORM *f, CONTROL *c)
{
    int k = f->keycode & 255;
    if (k == 127 || k == 8)
    {
        m_delete(f, c);
        f->keycode = 0;
    }
}

/* ---- reminders ---- looked for now and then: those whose time has come since the last look */

static long looked = -1;                        /* minutes since 1970 */
static struct { EVENT *e; long at; } later[8];

static void remind(EVENT *e, long day)
{
    char b[60], t[16];
    if (frm_remind.win)
    {
        return;
    }
    ctl_set_text(&remind_what, e->what);
    date_format(day, "%A %d %B", b, 40);
    if (e->time >= 0)
    {
        strcat(b, ", ");
        strcat(b, event_time(e, t));
    }
    ctl_set_text(&remind_when, b);
    ctl_set_text(&remind_where, e->where);
    frm_remind.data = e;
    frm_remind.tag = day;
    Cconout(7);
    form_show(&frm_remind);
}

void alarms(FORM *f, CONTROL *c)
{
    long now = date_today() * 1440 + time_now() / 60, d, at;
    int i;
    (void)f;
    (void)c;
    if (looked < 0 || now - looked > 1440)      /* since yesterday, at the start */
    {
        looked = looked < 0 ? now - 720 : now - 1440;
    }
    if (now <= looked || frm_remind.win || form_waiting())
    {
        return;
    }
    for (i = 0; i < 8; i++)
    {
        if (later[i].e && later[i].at <= now)
        {
            EVENT *e = later[i].e;
            int k;
            later[i].e = NULL;
            for (k = 0; k < nevents && events[k] != e; k++)
            {
            }
            if (k < nevents)
            {
                remind(e, event_next(e, date_today() - 1));
                return;
            }
        }
    }
    for (i = 0; i < nevents; i++)
    {
        EVENT *e = events[i];
        if (e->task || e->alarm < 0)
        {
            continue;
        }
        for (d = date_today() - 1; d <= date_today() + e->alarm / 1440 + 1; d++)
        {
            at = d * 1440 + (e->time < 0 ? 0 : e->time) - e->alarm;
            if (at > looked && at <= now && event_begins(e, d))
            {
                looked = at;                    /* others of the same minute come next */
                at = i;
                remind(e, d);
                for (i++; i < nevents; i++)
                {
                    EVENT *o = events[i];
                    if (!o->task && o->alarm >= 0 && event_begins(o, d) && d * 1440 + (o->time < 0 ? 0 : o->time) - o->alarm == looked)
                    {
                        int k;
                        for (k = 0; k < 8 && later[k].e; k++)
                        {
                        }
                        if (k < 8)
                        {
                            later[k].e = o;
                            later[k].at = now;
                        }
                    }
                }
                return;
            }
        }
    }
    looked = now;
}

void on_remind_later(FORM *f, CONTROL *c)
{
    int i;
    (void)c;
    for (i = 0; i < 8 && later[i].e; i++)
    {
    }
    if (i < 8)
    {
        later[i].e = f->data;
        later[i].at = date_today() * 1440 + time_now() / 60 + 5;
    }
    form_close(f);
}

void on_remind_done(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    looked--;                                   /* are there more? */
    looked++;
}

/* ---- the start ---- */

void cal_start(void)
{
    char p[140];
    int d = Dgetdrv();
    today = date_today();
    sprintf(p, "%c:", 'A' + d);
    Dgetpath(p + 2, 0);
    if (p[strlen(p) - 1] != '\\')
    {
        strcat(p, "\\");
    }
    strcat(p, "FCAL.ICS");
    strcpy(p, setting_text("calendar", p));
    ics_load(p, 0);
    if (!setting_text("window month", NULL))    /* the first time: as big as there is room for, since then the entries can be read */
    {
        GRECT r;
        wind_rect(0, WF_WORKXYWH, &r);
        form_place(&frm_month, r.x, r.y, r.w > 700 ? 700 : r.w, r.h > 500 ? 500 : r.h);
    }
    show_day(today);                            /* before there is a window: it is drawn once only */
    form_show(&frm_month);
    name_file(p);
    if (setting_number("week", 0))
    {
        open_view(&frm_week);
    }
    if (setting_number("agenda", 0))
    {
        open_view(&frm_agenda);
    }
    if (setting_number("tasks", 0))
    {
        open_view(&frm_tasks);
    }
    form_front(&frm_month);
    share_files(bring_in);
    port_open();
    app_every(10000, alarms);
}
