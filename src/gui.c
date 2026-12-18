/*
 * GTK 3 dashboard for the simulator.
 *
 *   os-sim [--scheduler fcfs|rr|mlfq] [--quantum N] [--files DIR] [--examples]
 *          [--input a,b,c] [--run N] [--screenshot out.png] [program.txt[@arrival] ...]
 *
 * --input gives answers for the programs' input requests in order (a dialog asks
 * once they run out); --run steps N ticks at start; --screenshot saves the window
 * as a PNG and quits.
 */
#include "os.h"
#include "gui.css.h"

#include <gtk/gtk.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define MAX_INPUTS 64
#define RUN_INTERVAL_MS 350

static const char *PROCESS_COLORS[MAX_PROCESSES] = {
    "#2a64b0", "#c8730c", "#7a3fa0", "#138a6c", "#c23b5a", "#4f5d6b", "#8c6a12", "#2b8aa6",
};
static const char *INK = "#1c2530";
static const char *MUTED = "#5e6b78";
static const char *LINE = "#d3dae1";
static const char *BLOCKED = "#b3261e";

typedef struct {
    char name[WORD_TEXT];
    char *text;
    int arrival;
} Program;

typedef struct {
    OS os;
    Program programs[MAX_PROCESSES];
    int program_count;
    char files[512];

    char *inputs[MAX_INPUTS];
    int input_count, input_next;

    guint timer;
    gboolean busy;
    char status[512];
    gboolean status_bad;

    GtkWidget *window, *root;
    GtkWidget *scheduler, *quantum, *quantum_label;
    GtkWidget *clock, *status_label;
    GtkWidget *add_button, *examples_button, *step_button, *run_button, *reset_button;
    GtkWidget *timeline, *memory;
    GtkWidget *process_grid, *queues_box, *resources_box;
    GtkTextBuffer *log, *console;
    GtkWidget *log_view, *console_view;
} App;

static void refresh(App *app);

/* ------------------------------------------------------------------ small helpers */

static void set_rgb(cairo_t *cr, const char *hex, double alpha) {
    GdkRGBA c;
    gdk_rgba_parse(&c, hex);
    cairo_set_source_rgba(cr, c.red, c.green, c.blue, alpha);
}

static PangoLayout *text_layout(cairo_t *cr, const char *font, const char *text) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, desc);
    pango_font_description_free(desc);
    pango_layout_set_text(layout, text, -1);
    return layout;
}

static void draw_text(cairo_t *cr, const char *font, const char *text, double x, double y, double max_width) {
    PangoLayout *layout = text_layout(cr, font, text);
    if (max_width > 0) {
        pango_layout_set_width(layout, (int) (max_width * PANGO_SCALE));
        pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
    }
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
}

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -G_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, G_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, G_PI / 2, G_PI);
    cairo_arc(cr, x + r, y + r, r, G_PI, 3 * G_PI / 2);
    cairo_close_path(cr);
}

static void add_class(GtkWidget *w, const char *name) {
    gtk_style_context_add_class(gtk_widget_get_style_context(w), name);
}

static GtkWidget *label(const char *text, const char *klass) {
    GtkWidget *l = gtk_label_new(text);
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    if (klass) add_class(l, klass);
    return l;
}

static void clear_container(GtkWidget *container) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *c = children; c; c = c->next) gtk_widget_destroy(GTK_WIDGET(c->data));
    g_list_free(children);
}

static GtkWidget *chip(int pid) {
    char text[16], klass[4];
    snprintf(text, sizeof text, "P%d", pid);
    snprintf(klass, sizeof klass, "p%d", pid);
    GtkWidget *c = gtk_label_new(text);
    add_class(c, "chip");
    add_class(c, klass);
    return c;
}

static void append_text(GtkTextBuffer *buffer, GtkWidget *view, const char *tag, const char *text) {
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    if (tag) gtk_text_buffer_insert_with_tags_by_name(buffer, &end, text, -1, tag, NULL);
    else gtk_text_buffer_insert(buffer, &end, text, -1);
    GtkTextMark *mark = gtk_text_buffer_get_mark(buffer, "end");
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_move_mark(buffer, mark, &end);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(view), mark);
}

/* ------------------------------------------------------------------ engine callbacks */

static void on_output(void *ctx, int pid, const char *text) {
    App *app = ctx;
    char prefix[16], tag[16];
    snprintf(prefix, sizeof prefix, "P%d  ", pid);
    snprintf(tag, sizeof tag, "p%d", pid);
    append_text(app->console, app->console_view, tag, prefix);
    append_text(app->console, app->console_view, NULL, text);
    append_text(app->console, app->console_view, NULL, "\n");
}

static void on_event(void *ctx, int clock, const char *message) {
    App *app = ctx;
    char stamp[32];
    snprintf(stamp, sizeof stamp, "%4d  ", clock);
    append_text(app->log, app->log_view, "clock", stamp);
    gboolean bad = strstr(message, "Deadlock") != NULL || strstr(message, "blocked") != NULL;
    append_text(app->log, app->log_view, bad ? "bad" : NULL, message);
    append_text(app->log, app->log_view, NULL, "\n");
    if (strstr(message, "Deadlock")) {
        snprintf(app->status, sizeof app->status, "%s", message);
        app->status_bad = TRUE;
    }
}

static bool on_input(void *ctx, int pid, const char *variable, char *buf, size_t size) {
    App *app = ctx;
    if (app->input_next < app->input_count) {
        snprintf(buf, size, "%s", app->inputs[app->input_next++]);
        return true;
    }
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Program input", GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "Skip", GTK_RESPONSE_CANCEL, "Enter value", GTK_RESPONSE_OK, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_OK);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);
    gtk_box_set_spacing(GTK_BOX(box), 8);
    char question[160];
    Process *p = os_process(&app->os, pid);
    snprintf(question, sizeof question, "P%d (%s) needs a value for %s.", pid, p ? p->name : "?", variable);
    GtkWidget *title = label(question, "dialog-title");
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry, FALSE, FALSE, 0);
    gtk_widget_show_all(dialog);
    int response = gtk_dialog_run(GTK_DIALOG(dialog));
    gboolean ok = response == GTK_RESPONSE_OK;
    if (ok) snprintf(buf, size, "%s", gtk_entry_get_text(GTK_ENTRY(entry)));
    gtk_widget_destroy(dialog);
    return ok;
}

/* ------------------------------------------------------------------ simulation control */

static Scheduler current_scheduler(App *app) {
    return (Scheduler) gtk_combo_box_get_active(GTK_COMBO_BOX(app->scheduler));
}

static void stop_timer(App *app) {
    if (app->timer) {
        g_source_remove(app->timer);
        app->timer = 0;
    }
}

/* Rebuilds the simulation from the program list with the current settings. */
static void reset(App *app) {
    stop_timer(app);
    Callbacks cb = {on_output, on_input, on_event, app};
    os_init(&app->os, current_scheduler(app), gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->quantum)), app->files, cb);
    app->input_next = 0;
    gtk_text_buffer_set_text(app->log, "", -1);
    gtk_text_buffer_set_text(app->console, "", -1);
    for (int i = 0; i < app->program_count; i++) {
        char error[256];
        os_add_program(&app->os, app->programs[i].name, app->programs[i].text, app->programs[i].arrival, error, sizeof error);
    }
    app->status_bad = FALSE;
    if (app->program_count == 0) snprintf(app->status, sizeof app->status, "Add a program, or load the three course programs.");
    else snprintf(app->status, sizeof app->status, "%d program%s loaded. Step through one tick at a time, or run.", app->program_count, app->program_count == 1 ? "" : "s");
    refresh(app);
}

static gboolean add_program(App *app, const char *name, const char *text, int arrival, char *error, size_t size) {
    if (app->program_count >= MAX_PROCESSES) {
        snprintf(error, size, "At most %d programs can run at once.", MAX_PROCESSES);
        return FALSE;
    }
    /* validate against a scratch simulator so a bad file never reaches the list */
    static OS check;
    Callbacks none = {0};
    os_init(&check, SCHEDULER_FCFS, 1, ".", none);
    if (!os_add_program(&check, name, text, arrival, error, size)) return FALSE;
    Program *p = &app->programs[app->program_count++];
    snprintf(p->name, sizeof p->name, "%s", name);
    p->text = g_strdup(text);
    p->arrival = arrival;
    return TRUE;
}

static gboolean add_program_file(App *app, const char *path, int arrival, char *error, size_t size) {
    char *text = NULL;
    if (!g_file_get_contents(path, &text, NULL, NULL)) {
        snprintf(error, size, "Can't open %s.", path);
        return FALSE;
    }
    char *base = g_path_get_basename(path);
    char *dot = strrchr(base, '.');
    if (dot && dot != base) *dot = '\0';
    gboolean ok = add_program(app, base, text, arrival, error, size);
    g_free(base);
    g_free(text);
    return ok;
}

static void clear_programs(App *app) {
    for (int i = 0; i < app->program_count; i++) g_free(app->programs[i].text);
    app->program_count = 0;
}

static void finish_status(App *app) {
    if (app->os.deadlocked) return; /* the deadlock message is already the status */
    if (os_finished(&app->os) && app->os.process_count > 0) {
        snprintf(app->status, sizeof app->status, "All programs finished after %d clock ticks.", app->os.clock);
    } else if (app->os.clock > 0) {
        const Tick *t = &app->os.ticks[app->os.clock - 1];
        if (t->pid) snprintf(app->status, sizeof app->status, "Tick %d: P%d ran %s.", app->os.clock - 1, t->pid, t->instruction);
        else snprintf(app->status, sizeof app->status, "Tick %d: no process was ready, so the CPU was idle.", app->os.clock - 1);
    }
}

static void step(App *app) {
    if (app->busy) return;
    app->busy = TRUE;
    os_step(&app->os);
    app->busy = FALSE;
    finish_status(app);
    if (os_finished(&app->os)) stop_timer(app);
    refresh(app);
}

static gboolean on_timer(gpointer data) {
    App *app = data;
    if (app->busy) return G_SOURCE_CONTINUE;
    step(app);
    return app->timer ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;
}

static void on_step(GtkButton *b, App *app) { (void) b; step(app); }

static void on_run(GtkButton *b, App *app) {
    (void) b;
    if (app->timer) stop_timer(app);
    else app->timer = g_timeout_add(RUN_INTERVAL_MS, on_timer, app);
    refresh(app);
}

static void on_reset(GtkButton *b, App *app) { (void) b; reset(app); }

static void on_settings_changed(GtkWidget *w, App *app) {
    (void) w;
    gboolean rr = current_scheduler(app) == SCHEDULER_RR;
    gtk_widget_set_sensitive(app->quantum, rr);
    gtk_widget_set_sensitive(app->quantum_label, rr);
    reset(app);
}

static char *find_example(const char *file) {
    const char *roots[] = {"programs", "../programs", NULL};
    for (int i = 0; roots[i]; i++) {
        char *path = g_build_filename(roots[i], file, NULL);
        if (g_file_test(path, G_FILE_TEST_EXISTS)) return path;
        g_free(path);
    }
    char *exe = g_file_read_link("/proc/self/exe", NULL);
    if (exe) {
        char *dir = g_path_get_dirname(exe);
        char *path = g_build_filename(dir, "..", "programs", file, NULL);
        g_free(dir);
        g_free(exe);
        if (g_file_test(path, G_FILE_TEST_EXISTS)) return path;
        g_free(path);
    }
    return NULL;
}

/* The course's test: program 1 arrives at 0, program 2 at 1, program 3 at 4. */
static gboolean load_examples(App *app, char *error, size_t size) {
    const char *files[] = {"program_1.txt", "program_2.txt", "program_3.txt"};
    const int arrivals[] = {0, 1, 4};
    clear_programs(app);
    for (int i = 0; i < 3; i++) {
        char *path = find_example(files[i]);
        if (!path) {
            snprintf(error, size, "Can't find programs/%s. Run the simulator from the project folder.", files[i]);
            return FALSE;
        }
        gboolean ok = add_program_file(app, path, arrivals[i], error, size);
        g_free(path);
        if (!ok) return FALSE;
    }
    return TRUE;
}

static void show_error(App *app, const char *message) {
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", message);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static void on_examples(GtkButton *b, App *app) {
    (void) b;
    char error[256];
    if (!load_examples(app, error, sizeof error)) show_error(app, error);
    reset(app);
}

static void on_add(GtkButton *b, App *app) {
    (void) b;
    GtkWidget *chooser = gtk_file_chooser_dialog_new("Add a program", GTK_WINDOW(app->window), GTK_FILE_CHOOSER_ACTION_OPEN,
        "Cancel", GTK_RESPONSE_CANCEL, "Add program", GTK_RESPONSE_ACCEPT, NULL);
    GtkWidget *extra = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *arrival = gtk_spin_button_new_with_range(0, 500, 1);
    gtk_box_pack_start(GTK_BOX(extra), gtk_label_new("Arrives at clock tick"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(extra), arrival, FALSE, FALSE, 0);
    gtk_widget_show_all(extra);
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(chooser), extra);
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Programs (*.txt)");
    gtk_file_filter_add_pattern(filter, "*.txt");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), filter);
    char *examples = find_example("program_1.txt");
    if (examples) {
        char *dir = g_path_get_dirname(examples);
        gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(chooser), dir);
        g_free(dir);
        g_free(examples);
    }
    if (gtk_dialog_run(GTK_DIALOG(chooser)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
        char error[256];
        int at = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(arrival));
        gtk_widget_destroy(chooser);
        if (add_program_file(app, path, at, error, sizeof error)) reset(app);
        else show_error(app, error);
        g_free(path);
        return;
    }
    gtk_widget_destroy(chooser);
}

/* ------------------------------------------------------------------ CPU timeline */

#define TL_LABEL 150
#define TL_TOP 26
#define TL_ROW 26
#define TL_LEGEND 30

static int timeline_height(const App *app) {
    int rows = app->os.process_count > 0 ? app->os.process_count : 1;
    return TL_TOP + rows * TL_ROW + TL_LEGEND + 6;
}

static void legend_item(cairo_t *cr, double *x, double y, const char *color, double alpha, gboolean hatch, const char *text) {
    set_rgb(cr, color, alpha);
    rounded_rect(cr, *x, y + 3, 14, 10, 2);
    cairo_fill(cr);
    if (hatch) {
        set_rgb(cr, BLOCKED, 0.9);
        cairo_rectangle(cr, *x, y + 11, 14, 2);
        cairo_fill(cr);
    }
    set_rgb(cr, MUTED, 1);
    draw_text(cr, "Inter 9", text, *x + 20, y, 0);
    PangoLayout *l = text_layout(cr, "Inter 9", text);
    int w, h;
    pango_layout_get_pixel_size(l, &w, &h);
    g_object_unref(l);
    *x += 20 + w + 22;
}

static gboolean draw_timeline(GtkWidget *widget, cairo_t *cr, App *app) {
    const OS *os = &app->os;
    double width = gtk_widget_get_allocated_width(widget);
    int n = os->process_count;
    int ticks = os->clock;
    int span = ticks < 40 ? 40 : ticks;
    double cell = (width - TL_LABEL - 8) / span;
    if (cell > 26) cell = 26;
    double x0 = TL_LABEL;

    /* tick numbers */
    int every = cell >= 14 ? 5 : 10;
    set_rgb(cr, MUTED, 1);
    for (int t = 0; t <= span; t += every) {
        char num[16];
        snprintf(num, sizeof num, "%d", t);
        draw_text(cr, "Inter 8", num, x0 + t * cell + 1, 4, 0);
        set_rgb(cr, LINE, 1);
        cairo_rectangle(cr, x0 + t * cell, TL_TOP - 6, 1, n * TL_ROW + 6);
        cairo_fill(cr);
        set_rgb(cr, MUTED, 1);
    }

    if (n == 0) {
        set_rgb(cr, MUTED, 1);
        draw_text(cr, "Inter 10", "Each row will show when a process ran, waited or was blocked.", x0, TL_TOP + 4, 0);
    }

    for (int i = 0; i < n; i++) {
        const Process *p = &os->processes[i];
        double y = TL_TOP + i * TL_ROW;
        set_rgb(cr, PROCESS_COLORS[i], 1);
        rounded_rect(cr, 0, y + 8, 10, 10, 2);
        cairo_fill(cr);
        char name[96];
        snprintf(name, sizeof name, "P%d  %s", p->pid, p->name);
        set_rgb(cr, INK, 1);
        draw_text(cr, "Inter Semi-Bold 9.5", name, 18, y + 4, TL_LABEL - 26);

        /* row guide */
        set_rgb(cr, LINE, 0.5);
        cairo_rectangle(cr, x0, y + TL_ROW - 1, span * cell, 1);
        cairo_fill(cr);

        for (int t = 0; t < ticks; t++) {
            ProcessState s = os->ticks[t].states[i];
            double cx = x0 + t * cell, cy = y + 4, cw = cell - 1, ch = TL_ROW - 8;
            switch (s) {
                case STATE_RUNNING:
                    set_rgb(cr, PROCESS_COLORS[i], 1);
                    rounded_rect(cr, cx, cy, cw, ch, 2);
                    cairo_fill(cr);
                    break;
                case STATE_READY:
                    set_rgb(cr, PROCESS_COLORS[i], 0.16);
                    cairo_rectangle(cr, cx, cy + 3, cell, ch - 6);
                    cairo_fill(cr);
                    break;
                case STATE_BLOCKED:
                    set_rgb(cr, BLOCKED, 0.10);
                    cairo_rectangle(cr, cx, cy + 3, cell, ch - 6);
                    cairo_fill(cr);
                    set_rgb(cr, BLOCKED, 0.85);
                    cairo_rectangle(cr, cx, cy + ch - 5, cell, 2);
                    cairo_fill(cr);
                    break;
                case STATE_WAITING_MEMORY:
                    set_rgb(cr, MUTED, 0.22);
                    cairo_rectangle(cr, cx, cy + 3, cell, ch - 6);
                    cairo_fill(cr);
                    break;
                default:
                    break;
            }
        }
        if (p->finish >= 0) {
            /* end marker */
            set_rgb(cr, INK, 1);
            cairo_rectangle(cr, x0 + p->finish * cell + 1, y + 6, 2, TL_ROW - 12);
            cairo_fill(cr);
        }
    }

    /* now marker */
    if (ticks > 0 && !os_finished(os)) {
        set_rgb(cr, INK, 0.55);
        cairo_rectangle(cr, x0 + ticks * cell, TL_TOP - 8, 1.5, n * TL_ROW + 8);
        cairo_fill(cr);
    }

    double lx = x0, ly = TL_TOP + (n > 0 ? n : 1) * TL_ROW + 10;
    legend_item(cr, &lx, ly, PROCESS_COLORS[0], 1, FALSE, "Running");
    legend_item(cr, &lx, ly, PROCESS_COLORS[0], 0.16, FALSE, "Ready, waiting for the CPU");
    legend_item(cr, &lx, ly, BLOCKED, 0.10, TRUE, "Blocked on a resource");
    legend_item(cr, &lx, ly, MUTED, 0.22, FALSE, "Waiting for memory");
    set_rgb(cr, INK, 1);
    cairo_rectangle(cr, lx, ly + 2, 2, 12);
    cairo_fill(cr);
    set_rgb(cr, MUTED, 1);
    draw_text(cr, "Inter 9", "Finished", lx + 8, ly, 0);
    return FALSE;
}

/* ------------------------------------------------------------------ memory */

#define MEM_COLS 3
#define MEM_ROWS (MEMORY_WORDS / MEM_COLS)
#define MEM_ROW 21

static gboolean draw_memory(GtkWidget *widget, cairo_t *cr, App *app) {
    const OS *os = &app->os;
    double width = gtk_widget_get_allocated_width(widget);
    double gap = 10;
    double col_w = (width - gap * (MEM_COLS - 1)) / MEM_COLS;
    int just_ran = os->clock > 0 ? os->ticks[os->clock - 1].word : -1;

    for (int i = 0; i < MEMORY_WORDS; i++) {
        const Word *w = &os->memory[i];
        int col = i / MEM_ROWS, row = i % MEM_ROWS;
        double x = col * (col_w + gap), y = row * MEM_ROW;
        const Process *owner = w->owner ? &os->processes[w->owner - 1] : NULL;
        gboolean stale = owner && owner->state == STATE_TERMINATED;
        const char *color = owner ? PROCESS_COLORS[w->owner - 1] : LINE;

        set_rgb(cr, owner && !stale ? color : "#ffffff", owner && !stale ? 0.07 : 1);
        cairo_rectangle(cr, x, y, col_w, MEM_ROW - 2);
        cairo_fill(cr);
        set_rgb(cr, owner ? color : LINE, stale ? 0.35 : 1);
        cairo_rectangle(cr, x, y, 3, MEM_ROW - 2);
        cairo_fill(cr);

        char index[16];
        snprintf(index, sizeof index, "%d", i);
        set_rgb(cr, MUTED, 0.8);
        PangoLayout *l = text_layout(cr, "Inter 8", index);
        int iw, ih;
        pango_layout_get_pixel_size(l, &iw, &ih);
        cairo_move_to(cr, x + 26 - iw, y + 4);
        pango_cairo_show_layout(cr, l);
        g_object_unref(l);

        if (!owner) {
            set_rgb(cr, "#a7b1bb", 1);
            draw_text(cr, "Inter 8.5", "free", x + 34, y + 3, 0);
        } else {
            double name_w = 78;
            const char *name = w->name[0] ? w->name : "(empty)";
            set_rgb(cr, stale ? "#a7b1bb" : (w->name[0] ? INK : "#a7b1bb"), 1);
            draw_text(cr, "Inter 8.5", name, x + 34, y + 3, name_w - 4);
            set_rgb(cr, stale ? "#a7b1bb" : INK, 1);
            draw_text(cr, "JetBrains Mono 8", w->value, x + 34 + name_w, y + 4, col_w - 34 - name_w - 6);
        }
        if (i == just_ran) {
            set_rgb(cr, INK, 1);
            cairo_set_line_width(cr, 1.5);
            cairo_rectangle(cr, x + 0.75, y + 0.75, col_w - 1.5, MEM_ROW - 3.5);
            cairo_stroke(cr);
        }
    }
    return FALSE;
}

/* ------------------------------------------------------------------ side panels */

static const char *state_class(ProcessState s) {
    switch (s) {
        case STATE_RUNNING: return "state-running";
        case STATE_READY: return "state-ready";
        case STATE_BLOCKED: return "state-blocked";
        case STATE_WAITING_MEMORY: return "state-waiting";
        case STATE_TERMINATED: return "state-done";
        default: return "state-later";
    }
}

static void refresh_processes(App *app) {
    GtkWidget *g = app->process_grid;
    clear_container(g);
    const char *heads[] = {"", "Process", "State", "Level", "Next instruction", "Done", "Memory"};
    for (int c = 0; c < 7; c++) gtk_grid_attach(GTK_GRID(g), label(heads[c], "table-head"), c, 0, 1, 1);
    if (app->os.process_count == 0) {
        gtk_grid_attach(GTK_GRID(g), label("No programs yet.", "empty"), 1, 1, 6, 1);
    }
    for (int i = 0; i < app->os.process_count; i++) {
        Process *p = &app->os.processes[i];
        int r = i + 1;
        char klass[16], text[96];
        snprintf(klass, sizeof klass, "p%d", p->pid);
        GtkWidget *sw = gtk_label_new("");
        add_class(sw, "swatch");
        add_class(sw, klass);
        gtk_widget_set_valign(sw, GTK_ALIGN_CENTER);
        gtk_grid_attach(GTK_GRID(g), sw, 0, r, 1, 1);

        snprintf(text, sizeof text, "P%d  %s", p->pid, p->name);
        gtk_grid_attach(GTK_GRID(g), label(text, NULL), 1, r, 1, 1);

        ProcessState s = p->state;
        if (s == STATE_RUNNING) s = STATE_READY; /* between ticks nothing is mid-instruction */
        if (app->os.running == p->pid) s = STATE_RUNNING;
        char state[64];
        if (s == STATE_NOT_ARRIVED) snprintf(state, sizeof state, "Arrives at %d", p->arrival);
        else if (s == STATE_BLOCKED) snprintf(state, sizeof state, "Blocked on %s", os_resource_name(p->blocked_on));
        else snprintf(state, sizeof state, "%s", os_state_name(s));
        GtkWidget *st = label(state, "state");
        add_class(st, state_class(s));
        gtk_widget_set_halign(st, GTK_ALIGN_START);
        gtk_grid_attach(GTK_GRID(g), st, 2, r, 1, 1);

        if (app->os.scheduler == SCHEDULER_MLFQ) snprintf(text, sizeof text, "%d", p->level);
        else snprintf(text, sizeof text, "-");
        gtk_grid_attach(GTK_GRID(g), label(text, "muted"), 3, r, 1, 1);

        gboolean loaded = p->state != STATE_NOT_ARRIVED && p->state != STATE_WAITING_MEMORY;
        int index = loaded ? p->pc - (p->lower + PCB_WORDS) : 0;
        const char *next = p->state == STATE_TERMINATED ? "" : p->instructions[index];
        GtkWidget *ins = label(next, "mono");
        gtk_label_set_ellipsize(GTK_LABEL(ins), PANGO_ELLIPSIZE_END);
        gtk_label_set_width_chars(GTK_LABEL(ins), 20);
        gtk_grid_attach(GTK_GRID(g), ins, 4, r, 1, 1);

        snprintf(text, sizeof text, "%d / %d", p->executed, p->instruction_count);
        gtk_grid_attach(GTK_GRID(g), label(text, "muted"), 5, r, 1, 1);

        if (loaded) snprintf(text, sizeof text, "%d-%d", p->lower, p->upper);
        else snprintf(text, sizeof text, "-");
        gtk_grid_attach(GTK_GRID(g), label(text, "muted"), 6, r, 1, 1);
    }
    gtk_widget_show_all(g);
}

static GtkWidget *queue_row(const char *title, const int *pids, int count) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *t = label(title, "queue-label");
    gtk_widget_set_size_request(t, 150, -1);
    gtk_box_pack_start(GTK_BOX(row), t, FALSE, FALSE, 0);
    if (count == 0) gtk_box_pack_start(GTK_BOX(row), label("empty", "empty"), FALSE, FALSE, 0);
    for (int i = 0; i < count; i++) gtk_box_pack_start(GTK_BOX(row), chip(pids[i]), FALSE, FALSE, 0);
    return row;
}

static void refresh_queues(App *app) {
    clear_container(app->queues_box);
    const OS *os = &app->os;
    int running[1] = {os->running};
    gtk_box_pack_start(GTK_BOX(app->queues_box), queue_row("Holding the CPU", running, os->running ? 1 : 0), FALSE, FALSE, 0);
    if (os->scheduler == SCHEDULER_MLFQ) {
        for (int l = 0; l < MLFQ_LEVELS; l++) {
            char title[64];
            int q = os_quantum_for(os, l + 1);
            snprintf(title, sizeof title, "Level %d, quantum %d%s", l + 1, q, l == MLFQ_LEVELS - 1 ? " (RR)" : "");
            gtk_box_pack_start(GTK_BOX(app->queues_box), queue_row(title, os->ready[l], os->ready_count[l]), FALSE, FALSE, 0);
        }
    } else {
        gtk_box_pack_start(GTK_BOX(app->queues_box), queue_row("Ready", os->ready[0], os->ready_count[0]), FALSE, FALSE, 0);
    }
    int blocked[MAX_PROCESSES], nb = 0;
    for (int i = 0; i < os->process_count; i++) {
        if (os->processes[i].state == STATE_BLOCKED) blocked[nb++] = os->processes[i].pid;
    }
    gtk_box_pack_start(GTK_BOX(app->queues_box), queue_row("Blocked", blocked, nb), FALSE, FALSE, 0);
    gtk_widget_show_all(app->queues_box);
}

static void refresh_resources(App *app) {
    clear_container(app->resources_box);
    for (int r = 0; r < RESOURCE_COUNT; r++) {
        const Mutex *m = &app->os.mutexes[r];
        GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        add_class(card, "resource");
        if (m->locked) add_class(card, "held");
        GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        gtk_box_pack_start(GTK_BOX(top), label(os_resource_name((Resource) r), "resource-name"), FALSE, FALSE, 0);
        if (m->locked) {
            gtk_box_pack_end(GTK_BOX(top), chip(m->owner), FALSE, FALSE, 0);
            gtk_box_pack_end(GTK_BOX(top), label("held by", "muted"), FALSE, FALSE, 0);
        } else {
            gtk_box_pack_end(GTK_BOX(top), label("free", "muted"), FALSE, FALSE, 0);
        }
        gtk_box_pack_start(GTK_BOX(card), top, FALSE, FALSE, 0);
        GtkWidget *waiting = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
        gtk_box_pack_start(GTK_BOX(waiting), label(m->waiting_count ? "waiting" : "nobody waiting", "panel-note"), FALSE, FALSE, 0);
        for (int i = 0; i < m->waiting_count; i++) gtk_box_pack_start(GTK_BOX(waiting), chip(m->waiting[i]), FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(card), waiting, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(app->resources_box), card, TRUE, TRUE, 0);
    }
    gtk_widget_show_all(app->resources_box);
}

static void refresh(App *app) {
    char text[64];
    snprintf(text, sizeof text, "Clock %d", app->os.clock);
    gtk_label_set_text(GTK_LABEL(app->clock), text);
    gtk_label_set_text(GTK_LABEL(app->status_label), app->status);
    GtkStyleContext *sc = gtk_widget_get_style_context(app->status_label);
    if (app->status_bad) gtk_style_context_add_class(sc, "bad");
    else gtk_style_context_remove_class(sc, "bad");

    gboolean done = os_finished(&app->os) || app->os.process_count == 0;
    gtk_widget_set_sensitive(app->step_button, !done && !app->timer);
    gtk_widget_set_sensitive(app->run_button, !done);
    gtk_button_set_label(GTK_BUTTON(app->run_button), app->timer ? "Pause" : "Run");
    gtk_widget_set_sensitive(app->add_button, app->os.clock == 0 && app->program_count < MAX_PROCESSES);
    gtk_widget_set_sensitive(app->examples_button, !app->timer);

    refresh_processes(app);
    refresh_queues(app);
    refresh_resources(app);
    gtk_widget_set_size_request(app->timeline, -1, timeline_height(app));
    gtk_widget_queue_draw(app->timeline);
    gtk_widget_queue_draw(app->memory);
}

/* ------------------------------------------------------------------ layout */

static GtkWidget *panel(const char *title, const char *note, GtkWidget *content) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_class(box, "panel");
    GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_box_pack_start(GTK_BOX(head), label(title, "panel-title"), FALSE, FALSE, 0);
    if (note) {
        GtkWidget *n = label(note, "panel-note");
        gtk_widget_set_valign(n, GTK_ALIGN_END);
        gtk_box_pack_start(GTK_BOX(head), n, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(box), head, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), content, TRUE, TRUE, 0);
    return box;
}

static GtkWidget *text_area(GtkTextBuffer **buffer, GtkWidget **view, const char *klass) {
    *view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(*view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(*view), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(*view), GTK_WRAP_WORD_CHAR);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(*view), 8);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(*view), 6);
    gtk_text_view_set_indent(GTK_TEXT_VIEW(*view), -42);
    add_class(*view, klass);
    *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(*view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(*buffer, &end);
    gtk_text_buffer_create_mark(*buffer, "end", &end, FALSE);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), *view);
    gtk_widget_set_vexpand(scroll, TRUE);
    return scroll;
}

static void build(App *app) {
    app->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app->window), "OS Simulator");
    gtk_window_set_default_size(GTK_WINDOW(app->window), 1440, 960);
    g_signal_connect(app->window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    app->root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    add_class(app->root, "root");
    gtk_container_add(GTK_CONTAINER(app->window), app->root);

    /* toolbar */
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    add_class(bar, "toolbar");
    gtk_box_pack_start(GTK_BOX(bar), label("OS Simulator", "app-title"), FALSE, FALSE, 0);
    GtkWidget *spacer = gtk_label_new("");
    gtk_widget_set_size_request(spacer, 18, -1);
    gtk_box_pack_start(GTK_BOX(bar), spacer, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(bar), label("Scheduler", "muted"), FALSE, FALSE, 0);
    app->scheduler = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->scheduler), "First come, first served");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->scheduler), "Round Robin");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->scheduler), "Multi-level feedback queue");
    gtk_box_pack_start(GTK_BOX(bar), app->scheduler, FALSE, FALSE, 0);
    app->quantum_label = label("Quantum", "muted");
    gtk_box_pack_start(GTK_BOX(bar), app->quantum_label, FALSE, FALSE, 6);
    app->quantum = gtk_spin_button_new_with_range(1, 20, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->quantum), 2);
    gtk_box_pack_start(GTK_BOX(bar), app->quantum, FALSE, FALSE, 0);

    app->examples_button = gtk_button_new_with_label("Load course programs");
    app->add_button = gtk_button_new_with_label("Add program...");
    gtk_box_pack_start(GTK_BOX(bar), app->examples_button, FALSE, FALSE, 12);
    gtk_box_pack_start(GTK_BOX(bar), app->add_button, FALSE, FALSE, 0);

    app->reset_button = gtk_button_new_with_label("Reset");
    app->run_button = gtk_button_new_with_label("Run");
    app->step_button = gtk_button_new_with_label("Step");
    add_class(app->step_button, "primary");
    gtk_widget_set_size_request(app->run_button, 72, -1);
    gtk_widget_set_size_request(app->step_button, 72, -1);
    gtk_box_pack_end(GTK_BOX(bar), app->step_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), app->run_button, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bar), app->reset_button, FALSE, FALSE, 0);
    app->clock = label("Clock 0", "clock");
    gtk_box_pack_end(GTK_BOX(bar), app->clock, FALSE, FALSE, 18);
    gtk_box_pack_start(GTK_BOX(app->root), bar, FALSE, FALSE, 0);

    GtkWidget *body = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(body), 14);
    gtk_box_pack_start(GTK_BOX(app->root), body, TRUE, TRUE, 0);

    app->status_label = label("", "status");
    gtk_box_pack_start(GTK_BOX(body), app->status_label, FALSE, FALSE, 0);

    app->timeline = gtk_drawing_area_new();
    g_signal_connect(app->timeline, "draw", G_CALLBACK(draw_timeline), app);
    gtk_box_pack_start(GTK_BOX(body), panel("CPU", "One instruction runs per clock tick.", app->timeline), FALSE, FALSE, 0);

    /* Two columns: the scheduler's view on the left, memory and output on the right. */
    GtkWidget *columns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_pack_start(GTK_BOX(body), columns, TRUE, TRUE, 0);

    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_size_request(left, 600, -1);
    gtk_box_pack_start(GTK_BOX(columns), left, FALSE, FALSE, 0);

    app->process_grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(app->process_grid), 14);
    gtk_grid_set_row_spacing(GTK_GRID(app->process_grid), 7);
    gtk_box_pack_start(GTK_BOX(left), panel("Processes", NULL, app->process_grid), FALSE, FALSE, 0);

    GtkWidget *sched = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    app->queues_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    gtk_box_pack_start(GTK_BOX(sched), panel("Queues", NULL, app->queues_box), TRUE, TRUE, 0);
    app->resources_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_size_request(app->resources_box, 200, -1);
    gtk_box_pack_start(GTK_BOX(sched), panel("Mutexes", NULL, app->resources_box), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left), sched, FALSE, FALSE, 0);

    GtkWidget *log_scroll = text_area(&app->log, &app->log_view, "log");
    gtk_box_pack_start(GTK_BOX(left), panel("Event log", NULL, log_scroll), TRUE, TRUE, 0);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_box_pack_start(GTK_BOX(columns), right, TRUE, TRUE, 0);

    app->memory = gtk_drawing_area_new();
    gtk_widget_set_size_request(app->memory, -1, MEM_ROWS * MEM_ROW);
    g_signal_connect(app->memory, "draw", G_CALLBACK(draw_memory), app);
    gtk_box_pack_start(GTK_BOX(right),
        panel("Memory", "60 words: each process holds its PCB, its instructions and 3 variables. The outlined word just ran.", app->memory),
        FALSE, FALSE, 0);

    GtkWidget *console_scroll = text_area(&app->console, &app->console_view, "console");
    gtk_box_pack_start(GTK_BOX(right), panel("Program output", NULL, console_scroll), TRUE, TRUE, 0);

    gtk_text_buffer_create_tag(app->log, "clock", "foreground", MUTED, NULL);
    gtk_text_buffer_create_tag(app->log, "bad", "foreground", BLOCKED, NULL);
    for (int i = 0; i < MAX_PROCESSES; i++) {
        char tag[16];
        snprintf(tag, sizeof tag, "p%d", i + 1);
        GdkRGBA c;
        gdk_rgba_parse(&c, PROCESS_COLORS[i]);
        /* lighten for the dark console */
        char light[16];
        snprintf(light, sizeof light, "#%02x%02x%02x", (int) (255 * (0.45 + 0.55 * c.red)), (int) (255 * (0.45 + 0.55 * c.green)), (int) (255 * (0.45 + 0.55 * c.blue)));
        gtk_text_buffer_create_tag(app->console, tag, "foreground", light, "weight", PANGO_WEIGHT_BOLD, NULL);
    }

    g_signal_connect(app->step_button, "clicked", G_CALLBACK(on_step), app);
    g_signal_connect(app->run_button, "clicked", G_CALLBACK(on_run), app);
    g_signal_connect(app->reset_button, "clicked", G_CALLBACK(on_reset), app);
    g_signal_connect(app->add_button, "clicked", G_CALLBACK(on_add), app);
    g_signal_connect(app->examples_button, "clicked", G_CALLBACK(on_examples), app);
}

/* ------------------------------------------------------------------ screenshots and main */

typedef struct {
    App *app;
    char *path;
} Shot;

static gboolean take_screenshot(gpointer data) {
    Shot *shot = data;
    GtkWidget *w = shot->app->window;
    int width = gtk_widget_get_allocated_width(w), height = gtk_widget_get_allocated_height(w);
    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_RGB24, width, height);
    cairo_t *cr = cairo_create(surface);
    gtk_widget_draw(w, cr);
    cairo_destroy(cr);
    cairo_status_t status = cairo_surface_write_to_png(surface, shot->path);
    cairo_surface_destroy(surface);
    if (status != CAIRO_STATUS_SUCCESS) g_printerr("Couldn't write %s\n", shot->path);
    gtk_main_quit();
    return G_SOURCE_REMOVE;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    static App app;
    snprintf(app.files, sizeof app.files, ".");
    int scheduler = SCHEDULER_FCFS, quantum = 2, run = 0;
    gboolean examples = FALSE;
    const char *screenshot = NULL;
    char *inputs = NULL;
    const char *paths[MAX_PROCESSES];
    int arrivals[MAX_PROCESSES], path_count = 0;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--scheduler") == 0 && i + 1 < argc) {
            const char *v = argv[++i];
            scheduler = strcmp(v, "rr") == 0 ? SCHEDULER_RR : strcmp(v, "mlfq") == 0 ? SCHEDULER_MLFQ : SCHEDULER_FCFS;
        } else if (strcmp(a, "--quantum") == 0 && i + 1 < argc) {
            quantum = atoi(argv[++i]);
        } else if (strcmp(a, "--files") == 0 && i + 1 < argc) {
            snprintf(app.files, sizeof app.files, "%s", argv[++i]);
        } else if (strcmp(a, "--input") == 0 && i + 1 < argc) {
            inputs = g_strdup(argv[++i]);
        } else if (strcmp(a, "--run") == 0 && i + 1 < argc) {
            run = atoi(argv[++i]);
        } else if (strcmp(a, "--screenshot") == 0 && i + 1 < argc) {
            screenshot = argv[++i];
        } else if (strcmp(a, "--examples") == 0) {
            examples = TRUE;
        } else if (a[0] != '-' && path_count < MAX_PROCESSES) {
            char *copy = g_strdup(a);
            char *at = strrchr(copy, '@');
            arrivals[path_count] = 0;
            if (at) { *at = '\0'; arrivals[path_count] = atoi(at + 1); }
            paths[path_count++] = copy;
        }
    }
    if (inputs) {
        for (char *t = strtok(inputs, ","); t && app.input_count < MAX_INPUTS; t = strtok(NULL, ",")) app.inputs[app.input_count++] = t;
    }

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css, APP_CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    build(&app);
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.scheduler), scheduler);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app.quantum), quantum > 0 ? quantum : 2);
    gtk_widget_set_sensitive(app.quantum, scheduler == SCHEDULER_RR);
    gtk_widget_set_sensitive(app.quantum_label, scheduler == SCHEDULER_RR);
    g_signal_connect(app.scheduler, "changed", G_CALLBACK(on_settings_changed), &app);
    g_signal_connect(app.quantum, "value-changed", G_CALLBACK(on_settings_changed), &app);

    char error[256];
    if (examples && !load_examples(&app, error, sizeof error)) g_printerr("%s\n", error);
    for (int i = 0; i < path_count; i++) {
        if (!add_program_file(&app, paths[i], arrivals[i], error, sizeof error)) g_printerr("%s\n", error);
    }
    reset(&app);
    for (int i = 0; i < run && !os_finished(&app.os); i++) os_step(&app.os);
    if (run) finish_status(&app);
    refresh(&app);

    gtk_widget_show_all(app.window);
    if (screenshot) {
        static Shot shot;
        shot.app = &app;
        shot.path = (char *) screenshot;
        g_timeout_add(700, take_screenshot, &shot);
    }
    gtk_main();
    return 0;
}
