/* Calendar files: iCalendar (.ICS), as other computers and telephones have them, and CSV for spreadsheets.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FCAL.H"

char cal_path[140];

/* ---- letters: others have UTF-8 ---- */

static const struct { unsigned short u; unsigned char a; } letters[] =
{
    { 0xe4, 0x84 }, { 0xf6, 0x94 }, { 0xfc, 0x81 }, { 0xc4, 0x8e }, { 0xd6, 0x99 }, { 0xdc, 0x9a }, { 0xdf, 0x9e }, { 0xe9, 0x82 }, { 0xe8, 0x8a }, { 0xea, 0x88 }, { 0xeb, 0x89 },
    { 0xe0, 0x85 }, { 0xe1, 0xa0 }, { 0xe2, 0x83 }, { 0xe5, 0x86 }, { 0xe7, 0x87 }, { 0xed, 0xa1 }, { 0xec, 0x8d }, { 0xee, 0x8c }, { 0xef, 0x8b }, { 0xf3, 0xa2 }, { 0xf2, 0x95 },
    { 0xf4, 0x93 }, { 0xfa, 0xa3 }, { 0xf9, 0x97 }, { 0xfb, 0x96 }, { 0xf1, 0xa4 }, { 0xc9, 0x90 }, { 0xa3, 0x9c }, { 0xb0, 0xf8 }, { 0xa7, 0xdd }, { 0xa9, 0xbd }, { 0xe6, 0x91 },
    { 0x2019, '\'' }, { 0x2018, '\'' }, { 0x201c, '"' }, { 0x201d, '"' }, { 0x2013, '-' }, { 0x2014, '-' }, { 0xa0, ' ' }, { 0, 0 }
};

/* ---- writing ---- */

typedef struct OUT
{
    char *b;
    long n, room;
    int bad, col;
} OUT;

static void put(OUT *o, int c)
{
    if (o->n + 2 > o->room)
    {
        char *q = realloc(o->b, o->room = o->room * 3 / 2 + 1000);
        if (!q)
        {
            o->bad = 1;
            return;
        }
        o->b = q;
    }
    o->b[o->n++] = c;
    o->b[o->n] = 0;
}

/* a line; lines longer than 75 go on in the next one, after a space */
static void line(OUT *o, const char *name, const char *s, int text)
{
    int i, col = strlen(name) + 1;
    while (*name)
    {
        put(o, *name++);
    }
    put(o, ':');
    for (; *s; s++)
    {
        int c = *s & 255, u = 0;
        if (col > 70)
        {
            put(o, '\r');
            put(o, '\n');
            put(o, ' ');
            col = 1;
        }
        if (text && (c == '\\' || c == ';' || c == ','))
        {
            put(o, '\\');
            col++;
        }
        if (text && c == '\n')
        {
            put(o, '\\');
            c = 'n';
        }
        if (c >= 128)
        {
            for (i = 0; letters[i].u && letters[i].a != c; i++)
            {
            }
            u = letters[i].u ? letters[i].u : '?';
        }
        if (u >= 128)
        {
            put(o, 0xc0 | u >> 6);
            c = 0x80 | (u & 63);
        }
        put(o, u && u < 128 ? u : c);
        col++;
    }
    put(o, '\r');
    put(o, '\n');
}

static char *stamp(long day, int time, char *b)
{
    int y, m, d;
    date_split(day, &y, &m, &d);
    if (time < 0)
    {
        sprintf(b, "%04d%02d%02d", y, m, d);
    }
    else
    {
        sprintf(b, "%04d%02d%02dT%02d%02d00", y, m, d, time / 60, time % 60);
    }
    return b;
}

static void one(OUT *o, const EVENT *e)
{
    static const char *const often[] = { "", "DAILY", "WEEKLY", "MONTHLY", "YEARLY" };
    char b[90], t[20];
    int i;
    line(o, "BEGIN", e->task ? "VTODO" : "VEVENT", 0);
    line(o, "UID", e->uid, 0);
    line(o, "DTSTAMP", stamp(e->day == DATE_NONE ? 0 : e->day, 0, b), 0);
    line(o, "SUMMARY", e->what, 1);
    if (*e->where)
    {
        line(o, "LOCATION", e->where, 1);
    }
    if (*e->note)
    {
        line(o, "DESCRIPTION", e->note, 1);
    }
    if (e->task)
    {
        if (e->day != DATE_NONE)
        {
            line(o, "DUE;VALUE=DATE", stamp(e->day, -1, b), 0);
        }
        line(o, "PRIORITY", e->prio == 0 ? "1" : e->prio == 1 ? "5" : "9", 0);
        line(o, "STATUS", e->done ? "COMPLETED" : "NEEDS-ACTION", 0);
        line(o, "END", "VTODO", 0);
        return;
    }
    if (e->time < 0)
    {
        line(o, "DTSTART;VALUE=DATE", stamp(e->day, -1, b), 0);
        line(o, "DTEND;VALUE=DATE", stamp(e->day + e->length, -1, b), 0);
    }
    else
    {
        line(o, "DTSTART", stamp(e->day, e->time, b), 0);
        i = e->time + e->length;
        line(o, "DTEND", stamp(e->day + i / 1440, i % 1440, b), 0);
    }
    line(o, "CATEGORIES", kind_name[e->kind & 7], 1);
    if (e->again)
    {
        sprintf(b, "FREQ=%s", often[e->again]);
        if (e->each > 1)
        {
            sprintf(b + strlen(b), ";INTERVAL=%d", e->each);
        }
        if (e->until != DATE_NONE)
        {
            sprintf(b + strlen(b), ";UNTIL=%s", stamp(e->until, e->time < 0 ? -1 : 1439, t));
        }
        line(o, "RRULE", b, 0);
        for (i = 0; i < e->nskip; i++)
        {
            line(o, e->time < 0 ? "EXDATE;VALUE=DATE" : "EXDATE", stamp(e->skip[i], e->time, b), 0);
        }
    }
    if (e->alarm >= 0)
    {
        line(o, "BEGIN", "VALARM", 0);
        line(o, "ACTION", "DISPLAY", 0);
        line(o, "DESCRIPTION", e->what, 1);
        sprintf(b, "-PT%dM", e->alarm);
        line(o, "TRIGGER", b, 0);
        line(o, "END", "VALARM", 0);
    }
    line(o, "END", "VEVENT", 0);
}

char *ics_write(EVENT **list, int n, long *size)
{
    OUT o;
    int i;
    memset(&o, 0, sizeof o);
    line(&o, "BEGIN", "VCALENDAR", 0);
    line(&o, "VERSION", "2.0", 0);
    line(&o, "PRODID", "-//FCal//Atari//EN", 0);
    for (i = 0; i < n; i++)
    {
        one(&o, list[i]);
    }
    line(&o, "END", "VCALENDAR", 0);
    if (o.bad)
    {
        free(o.b);
        return NULL;
    }
    *size = o.n;
    return o.b;
}

int ics_save(const char *path)
{
    long size;
    char *b = ics_write(events, nevents, &size);
    int ok = b && file_write(path, b, size);
    free(b);
    return ok;
}

int store(void)
{
    int ok;
    graf_mouse(BUSYBEE, NULL);
    ok = ics_save(cal_path);
    graf_mouse(ARROW, NULL);
    if (ok)
    {
        altered = 0;
    }
    return ok;
}

/* ---- reading ---- */

/* UTF-8 to the Atari's letters, and \n \, \; as they are meant */
static void take(char *to, const char *s, int size)
{
    int n = 0, i;
    for (; *s && n < size - 1; s++)
    {
        int c = *s & 255;
        long u;
        if (c == '\\' && s[1])
        {
            c = *++s;
            c = c == 'n' || c == 'N' ? '\n' : c;
        }
        else if (c >= 0xc0 && (s[1] & 0xc0) == 0x80)
        {
            int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
            u = c & (0x3f >> more);
            while (more-- && (s[1] & 0xc0) == 0x80)
            {
                u = u << 6 | (*++s & 63);
            }
            for (i = 0; letters[i].u && letters[i].u != u; i++)
            {
            }
            c = letters[i].u ? letters[i].a : '?';
        }
        to[n++] = c;
    }
    to[n] = 0;
}

/* 20261224, 20261224T140000. Z at the end: Greenwich time, which we take for ours */
static int read_time(const char *s, long *day, int *time)
{
    int y, m, d, i;
    for (i = 0; i < 8; i++)
    {
        if (!isdigit(s[i]))
        {
            return 0;
        }
    }
    y = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + s[3] - '0';
    m = (s[4] - '0') * 10 + s[5] - '0';
    d = (s[6] - '0') * 10 + s[7] - '0';
    *day = date_make(y, m, d);
    *time = s[8] == 'T' && isdigit(s[9]) ? (s[9] - '0') * 600 + (s[10] - '0') * 60 + (s[11] - '0') * 10 + s[12] - '0' : -1;
    return 1;
}

/* -PT15M, -P1DT2H: minutes before */
static int read_span(const char *s)
{
    int n = 0, v = 0;
    if (*s != '-')
    {
        return 0;
    }
    for (; *s; s++)
    {
        if (isdigit(*s))
        {
            v = v * 10 + *s - '0';
        }
        else
        {
            n += *s == 'W' ? v * 10080 : *s == 'D' ? v * 1440 : *s == 'H' ? v * 60 : *s == 'M' ? v : 0;
            v = 0;
        }
    }
    return n;
}

static const char *after(const char *s, const char *what)
{
    const char *p = strstr(s, what);
    return p ? p + strlen(what) : NULL;
}

int ics_read(char *t)
{
    static const char *const often[] = { "", "DAILY", "WEEKLY", "MONTHLY", "YEARLY" };
    EVENT *e = NULL;
    char *q, *o, *l, *v;
    int n = 0, alarm = 0, time, end_time = -1, i, k;
    long day, end = DATE_NONE;
    for (q = o = t; *q; q++)                    /* lines that go on are joined */
    {
        if (*q == '\n' && (q[1] == ' ' || q[1] == '\t'))
        {
            if (o > t && o[-1] == '\r')
            {
                o--;
            }
            q++;
            continue;
        }
        *o++ = *q;
    }
    *o = 0;
    for (l = t; *l; l = q)
    {
        q = l + strcspn(l, "\r\n");
        while (*q == '\r' || *q == '\n')
        {
            *q++ = 0;
        }
        v = l;
        for (i = 0; *v && (*v != ':' || i); v++)
        {
            i ^= *v == '"';
        }
        if (!*v)
        {
            continue;
        }
        *v++ = 0;
        k = strcspn(l, ";");
#define IS(name) (k == sizeof name - 1 && !strnicmp(l, name, k))
        if (IS("BEGIN"))
        {
            if (!stricmp(v, "VEVENT") || !stricmp(v, "VTODO"))
            {
                free(e);
                e = event_new();
                if (!e)
                {
                    return n;
                }
                e->task = toupper(v[1]) == 'T';
                e->day = DATE_NONE;
                end = DATE_NONE;
                end_time = -1;
            }
            alarm |= !stricmp(v, "VALARM");
            continue;
        }
        if (!e)
        {
            continue;
        }
        if (IS("END"))
        {
            if (!stricmp(v, "VALARM"))
            {
                alarm = 0;
                continue;
            }
            if (!e->task && e->day == DATE_NONE)
            {
                free(e);
                e = NULL;
                continue;
            }
            if (!e->task && end != DATE_NONE)
            {
                e->length = e->time < 0 ? end - e->day : (end - e->day) * 1440 + (end_time < 0 ? 0 : end_time) - e->time;
            }
            if (e->time < 0 && e->length < 1)
            {
                e->length = 1;
            }
            if (e->length < 0)
            {
                e->length = 0;
            }
            for (i = 0; i < nevents && strcmp(events[i]->uid, e->uid); i++)
            {
            }
            if (i < nevents)                    /* it is there already: this is a newer one */
            {
                *events[i] = *e;
                free(e);
                n++;
            }
            else if (event_add(e))
            {
                n++;
            }
            else
            {
                free(e);
                return n;
            }
            e = NULL;
            continue;
        }
        if (alarm)
        {
            if (IS("TRIGGER"))
            {
                e->alarm = read_span(v);
            }
            continue;
        }
        if (IS("SUMMARY"))
        {
            take(e->what, v, sizeof e->what);
        }
        else if (IS("LOCATION"))
        {
            take(e->where, v, sizeof e->where);
        }
        else if (IS("DESCRIPTION"))
        {
            take(e->note, v, sizeof e->note);
        }
        else if (IS("UID"))
        {
            sprintf(e->uid, "%.39s", v);
        }
        else if (IS("DTSTART") && read_time(v, &day, &time))
        {
            if (!e->task)
            {
                e->day = day;
                e->time = time;
                e->length = time < 0;
            }
        }
        else if (IS("DTEND") && read_time(v, &day, &time))
        {
            end = day;
            end_time = time;
        }
        else if (IS("DURATION"))
        {
            char d[40];
            sprintf(d, "-%.38s", v);
            end = DATE_NONE;
            i = read_span(d);
            e->length = e->time < 0 ? i / 1440 : i;
        }
        else if (IS("DUE") && read_time(v, &day, &time))
        {
            e->day = day;
        }
        else if (IS("PRIORITY"))
        {
            i = atoi(v);
            e->prio = i == 0 ? 1 : i < 5 ? 0 : i == 5 ? 1 : 2;
        }
        else if (IS("STATUS"))
        {
            e->done = !stricmp(v, "COMPLETED");
        }
        else if (IS("CATEGORIES"))
        {
            for (i = 0; i < 8; i++)
            {
                if (!strnicmp(v, kind_name[i], strlen(kind_name[i])))
                {
                    e->kind = i;
                }
            }
        }
        else if (IS("EXDATE") && read_time(v, &day, &time))
        {
            if (e->nskip < SKIPS)
            {
                e->skip[e->nskip++] = day;
            }
        }
        else if (IS("RRULE"))
        {
            const char *w = after(v, "FREQ=");
            for (i = 1; w && i < 5; i++)
            {
                if (!strnicmp(w, often[i], strlen(often[i])))
                {
                    e->again = i;
                }
            }
            w = after(v, "INTERVAL=");
            e->each = w && atoi(w) > 0 ? atoi(w) : 1;
            w = after(v, "UNTIL=");
            if (w && read_time(w, &day, &time))
            {
                e->until = day;
            }
            w = after(v, "COUNT=");
            if (w && atoi(w) > 0 && e->day != DATE_NONE)
            {
                int c = (atoi(w) - 1) * e->each;
                e->until = e->again == DAILY ? e->day + c : e->again == WEEKLY ? e->day + 7L * c : date_add_months(e->day, e->again == YEARLY ? 12 * c : c);
            }
        }
    }
    free(e);
    return n;
}

int ics_load(const char *path, int add)
{
    char *b = file_read(path, NULL);
    int n;
    if (!b)
    {
        return -1;
    }
    if (!strstr(b, "BEGIN:VCALENDAR"))
    {
        free(b);
        return -1;
    }
    if (!add)
    {
        events_clear();
    }
    n = ics_read(b);
    free(b);
    return n;
}

/* ---- for spreadsheets ---- */

static void field(OUT *o, const char *s, int last)
{
    int quoted = s[strcspn(s, ",;\"")] != 0;
    if (quoted)
    {
        put(o, '"');
    }
    for (; *s; s++)
    {
        put(o, *s == '\n' ? ' ' : *s);
        if (*s == '"')
        {
            put(o, '"');
        }
    }
    if (quoted)
    {
        put(o, '"');
    }
    if (last)
    {
        put(o, '\r');
        put(o, '\n');
    }
    else
    {
        put(o, ',');
    }
}

char *csv_write(long from, long to, long *size)
{
    static const char *const head[] = { "Day", "From", "To", "What", "Where", "Kind", "Notes" };
    EVENT *list[60];
    OUT o;
    char b[20];
    int i, n;
    memset(&o, 0, sizeof o);
    for (i = 0; i < 7; i++)
    {
        field(&o, head[i], i == 6);
    }
    for (; from <= to; from++)
    {
        n = events_of(from, list, 60);
        for (i = 0; i < n; i++)
        {
            EVENT *e = list[i];
            field(&o, date_format(from, "%y-%m-%D", b, 20), 0);
            field(&o, e->time < 0 ? "" : time_text(e->time, b), 0);
            field(&o, e->time < 0 ? "" : time_text(e->time + e->length, b), 0);
            field(&o, e->what, 0);
            field(&o, e->where, 0);
            field(&o, kind_name[e->kind & 7], 0);
            field(&o, e->note, 1);
        }
    }
    *size = o.n;
    if (o.bad)
    {
        free(o.b);
        return NULL;
    }
    return o.b;
}
