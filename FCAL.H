/* FCal, a calendar for the Atari. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#ifndef FCAL_H
#define FCAL_H
#include "FORMS.H"
#include <formlow.h>
#include <date.h>
#include <draw.h>
#include <drag.h>
#include <easy.h>
#include <folder.h>
#include <grid.h>
#include <share.h>
#include <table.h>
#include <toolbar.h>
#include <tos.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NEVER, DAILY, WEEKLY, MONTHLY, YEARLY };
#define SKIPS 16

typedef struct EVENT
{
    char what[60], where[40], note[160];
    long day, until;                            /* the first day; the last one that it can begin on, or DATE_NONE */
    short time, length;                         /* minutes from midnight, -1: all day; minutes, or days */
    short again, each;                          /* NEVER...; every how many days, weeks... */
    short alarm;                                /* minutes before; -1: none */
    short kind, task, done, prio;               /* a task has day DATE_NONE if there is no hurry; prio 0 is high */
    long skip[SKIPS];                           /* days on which it does not happen this time */
    short nskip;
    char uid[40];
} EVENT;

/* EVENTS.C: all of them */
extern EVENT **events;
extern int nevents, altered;
EVENT *event_new(void);                         /* empty, not in the list */
int   event_add(EVENT *e);                      /* 0: no memory */
void  event_remove(EVENT *e);
void  events_clear(void);
int   event_begins(const EVENT *e, long day);   /* does it begin on that day? */
int   event_is_on(const EVENT *e, long day);    /* or go on? */
int   events_of(long day, EVENT **list, int most);          /* sorted by time */
long  event_next(const EVENT *e, long from);    /* the next day that it begins, or DATE_NONE. Within ten years */
char *time_text(int minutes, char *b);          /* 14:05 */
int   time_parse(const char *s);                /* -1: it is none */
char *event_time(const EVENT *e, char *b);      /* "14:00-15:30", or "" */
int   event_color(const EVENT *e);
extern const char *const kind_name[8];

/* ICS.C: files */
int   ics_load(const char *path, int add);      /* how many; -1: it can't be read. add: to what is there */
int   ics_save(const char *path);
int   ics_read(char *text);                     /* the same from memory; it is changed */
char *ics_write(EVENT **list, int n, long *size);
char *csv_write(long from, long to, long *size);
int   store(void);                              /* the calendar itself. 0: it could not be written */
extern char cal_path[140];

/* VIEWS.C */
extern long today;                              /* the day that is chosen */
void  show_all(void);                           /* after any change */
void  show_day(long day);
void  open_view(FORM *f);
int   event_edit(EVENT *e, long day);           /* the dialog; e NULL: a new one on that day, at time */
int   task_edit(EVENT *e);
EVENT *chosen_event(long *day);                 /* in the window in front; NULL: none */
void  delete_event(EVENT *e, long day);
void  changed(void);
extern int new_time;
extern char find_what[40];
extern int found_only;

/* MAIN.C */
void  bring_in(const char *path);
void  alarms(FORM *f, CONTROL *c);
void  m_new(FORM *f, CONTROL *c); void m_find(FORM *f, CONTROL *c); void m_week(FORM *f, CONTROL *c); void m_agenda(FORM *f, CONTROL *c); void m_tasks(FORM *f, CONTROL *c); void m_today(FORM *f, CONTROL *c); void m_new_task(FORM *f, CONTROL *c); void m_change(FORM *f, CONTROL *c);
void  on_drop(FORM *f, CONTROL *c); void m_delete(FORM *f, CONTROL *c);

/* PORT.C */
void  port_open(void);
#endif
