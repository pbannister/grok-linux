#include "desktop/desktop_core.h"
#include "util/file_system.h"

#include <gtk/gtk.h>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

struct async_job_o {
    std::function<void()> work;
    std::function<void()> done;
};

gboolean run_on_main(gpointer p_data) {
    auto* p_job = static_cast<async_job_o*>(p_data);
    if (p_job->done) {
        p_job->done();
    }
    delete p_job;
    return G_SOURCE_REMOVE;
}

gpointer async_thread(gpointer p_data) {
    auto* p_job = static_cast<async_job_o*>(p_data);
    p_job->work();
    g_idle_add(run_on_main, p_job);
    return nullptr;
}

void run_async(std::function<void()> work, std::function<void()> done) {
    auto* p_job = new async_job_o{std::move(work), std::move(done)};
    GThread* p_thread = g_thread_new("desktop-work", async_thread, p_job);
    g_thread_unref(p_thread);
}

struct app_state_o {
    intent::desktop_paths_o paths;
    intent::desktop_cli_adapter_o adapter;
    std::vector<intent::desktop_document_o> documents;
    std::map<std::string, bool> selections;
    intent::desktop_draft_state_o draft;
    bool has_draft = false;
    bool updating = false;
    GtkApplication* application = nullptr;
    GtkWindow* window = nullptr;
    GtkWidget* library = nullptr;
    GtkWidget* search = nullptr;
    GtkWidget* stack = nullptr;
    GtkWidget* source_label = nullptr;
    GtkWidget* source_box = nullptr;
    GtkWidget* title_entry = nullptr;
    GtkWidget* required_check = nullptr;
    GtkWidget* status_label = nullptr;
    GtkWidget* json_view = nullptr;
    GtkWidget* selection_label = nullptr;
};

void update_selection_label(app_state_o* p_state) {
    int i_count = 0;
    for (const auto& o_pair : p_state->selections) {
        if (o_pair.second) {
            ++i_count;
        }
    }
    const std::string s_text = std::to_string(i_count) + " selected";
    gtk_label_set_text(GTK_LABEL(p_state->selection_label), s_text.c_str());
}

void show_message(app_state_o* p_state, const char* p_title, const std::string& s_message) {
    GtkWidget* p_dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(p_dialog), p_title);
    gtk_window_set_transient_for(GTK_WINDOW(p_dialog), p_state->window);
    gtk_window_set_modal(GTK_WINDOW(p_dialog), TRUE);
    gtk_window_set_default_size(GTK_WINDOW(p_dialog), 480, 200);
    GtkWidget* p_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(p_box, 12);
    gtk_widget_set_margin_bottom(p_box, 12);
    gtk_widget_set_margin_start(p_box, 12);
    gtk_widget_set_margin_end(p_box, 12);
    GtkWidget* p_label = gtk_label_new(s_message.c_str());
    gtk_label_set_wrap(GTK_LABEL(p_label), TRUE);
    gtk_label_set_xalign(GTK_LABEL(p_label), 0.0f);
    gtk_box_append(GTK_BOX(p_box), p_label);
    GtkWidget* p_button = gtk_button_new_with_label("OK");
    g_signal_connect_swapped(p_button, "clicked", G_CALLBACK(gtk_window_destroy), p_dialog);
    gtk_box_append(GTK_BOX(p_box), p_button);
    gtk_window_set_child(GTK_WINDOW(p_dialog), p_box);
    gtk_window_present(GTK_WINDOW(p_dialog));
}

std::string json_text(const intent::json_value_o& o_value) {
    return intent::json_write_canonical(o_value);
}

void sync_fields_from_draft(app_state_o* p_state) {
    if (!p_state->has_draft) {
        return;
    }
    p_state->updating = true;
    intent::json_parse_result_o o_parse = intent::json_parse(p_state->draft.s_text);
    if (o_parse.is_ok && intent::json_value_o::kind_e::object_value == o_parse.value.kind) {
        const intent::json_value_o* p_intents = json_object_get(o_parse.value, "intents");
        std::string s_title;
        bool is_required = false;
        if (nullptr != p_intents && intent::json_value_o::kind_e::array_value == p_intents->kind &&
            p_intents->array_data && !p_intents->array_data->items.empty()) {
            const intent::json_value_o& o_first = p_intents->array_data->items.front();
            const intent::json_value_o* p_title = json_object_get(o_first, "title");
            if (nullptr != p_title && intent::json_value_o::kind_e::string_value == p_title->kind) {
                s_title = p_title->string_data;
            }
            const intent::json_value_o* p_req = json_object_get(o_first, "required");
            if (nullptr != p_req && intent::json_value_o::kind_e::boolean_value == p_req->kind) {
                is_required = p_req->boolean_data;
            }
        }
        gtk_editable_set_text(GTK_EDITABLE(p_state->title_entry), s_title.c_str());
        gtk_check_button_set_active(GTK_CHECK_BUTTON(p_state->required_check), is_required);
    }
    GtkTextBuffer* p_buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(p_state->json_view));
    gtk_text_buffer_set_text(p_buffer, p_state->draft.s_text.c_str(), -1);
    gtk_label_set_text(GTK_LABEL(p_state->status_label), p_state->draft.s_status.c_str());
    p_state->updating = false;
}

std::string get_json_view_text(app_state_o* p_state) {
    GtkTextBuffer* p_buffer =
        gtk_text_view_get_buffer(GTK_TEXT_VIEW(p_state->json_view));
    GtkTextIter o_start;
    GtkTextIter o_end;
    gtk_text_buffer_get_bounds(p_buffer, &o_start, &o_end);
    gchar* p_text = gtk_text_buffer_get_text(p_buffer, &o_start, &o_end, FALSE);
    std::string s_text = nullptr == p_text ? std::string() : std::string(p_text);
    g_free(p_text);
    return s_text;
}

void update_draft_fields_from_json(app_state_o* p_state, bool is_from_title, bool is_from_required) {
    if (!p_state->has_draft || p_state->updating) {
        return;
    }
    const intent::json_parse_result_o o_parse = intent::json_parse(p_state->draft.s_text);
    if (!o_parse.is_ok || intent::json_value_o::kind_e::object_value != o_parse.value.kind) {
        return;
    }
    intent::json_value_o o_root = o_parse.value;
    const intent::json_value_o* p_existing = intent::json_object_get(o_root, "intents");
    intent::json_value_o o_intents;
    if (nullptr != p_existing && intent::json_value_o::kind_e::array_value == p_existing->kind &&
        p_existing->array_data && !p_existing->array_data->items.empty()) {
        o_intents = *p_existing;
        intent::json_value_o& o_first = o_intents.array_data->items.front();
        if (is_from_title) {
            intent::json_object_set(
                o_first, "title",
                intent::json_make_string(gtk_editable_get_text(GTK_EDITABLE(p_state->title_entry))));
        }
        if (is_from_required) {
            intent::json_object_set(
                o_first, "required",
                intent::json_make_bool(gtk_check_button_get_active(
                    GTK_CHECK_BUTTON(p_state->required_check))));
        }
        intent::json_object_set(o_root, "intents", o_intents);
        std::string s_error;
        if (intent::desktop_draft_apply_json(p_state->draft, json_text(o_root) + "\n", s_error)) {
            sync_fields_from_draft(p_state);
        }
    }
}

void open_document_path(app_state_o* p_state, const std::string& s_path) {
    std::string s_error;
    if (!intent::desktop_library_add(s_path, p_state->documents, s_error)) {
        show_message(p_state, "Open engram", s_error);
        return;
    }
    const intent::desktop_document_o& o_doc = p_state->documents.back();
    GtkListBoxRow* p_row = GTK_LIST_BOX_ROW(gtk_list_box_row_new());
    GtkWidget* p_label = gtk_label_new(o_doc.s_name.c_str());
    gtk_label_set_xalign(GTK_LABEL(p_label), 0.0f);
    gtk_list_box_row_set_child(p_row, p_label);
    gint i_index = static_cast<gint>(p_state->documents.size() - 1);
    g_object_set_data(G_OBJECT(p_row), "index", GINT_TO_POINTER(i_index));
    gtk_list_box_append(GTK_LIST_BOX(p_state->library), GTK_WIDGET(p_row));
    (void)o_doc;
}

void on_open_ready(GObject* p_source, GAsyncResult* p_result, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    GError* p_error = nullptr;
    GFile* p_file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(p_source), p_result, &p_error);
    if (nullptr != p_file) {
        gchar* p_path = g_file_get_path(p_file);
        if (nullptr != p_path) {
            open_document_path(p_state, p_path);
            g_free(p_path);
        }
        g_object_unref(p_file);
    }
    if (nullptr != p_error) {
        g_error_free(p_error);
    }
}

void on_open_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    GtkFileDialog* p_dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(p_dialog, "Open engram");
    gtk_file_dialog_open(p_dialog, p_state->window, nullptr, on_open_ready, p_state);
    g_object_unref(p_dialog);
}

std::string selection_key(const intent::desktop_document_o& o_doc,
                          const std::string& s_intent, const std::string& s_ability) {
    return o_doc.s_path + "|" + s_intent + "|" + s_ability;
}

void show_source(app_state_o* p_state, int i_index) {
    if (i_index < 0 || static_cast<size_t>(i_index) >= p_state->documents.size()) {
        return;
    }
    const intent::desktop_document_o& o_doc = p_state->documents[static_cast<size_t>(i_index)];
    const std::string s_status = o_doc.is_valid ? (o_doc.is_dirty ? "Draft" : "Valid") : "Invalid";
    gtk_label_set_text(GTK_LABEL(p_state->source_label),
                       (o_doc.s_name + " · " + s_status).c_str());
    GtkWidget* p_child = gtk_widget_get_first_child(p_state->source_box);
    while (nullptr != p_child) {
        GtkWidget* p_next = gtk_widget_get_next_sibling(p_child);
        gtk_box_remove(GTK_BOX(p_state->source_box), p_child);
        p_child = p_next;
    }
    if (!o_doc.is_valid) {
        GtkWidget* p_error = gtk_label_new(o_doc.s_error.c_str());
        gtk_label_set_wrap(GTK_LABEL(p_error), TRUE);
        gtk_box_append(GTK_BOX(p_state->source_box), p_error);
    }
    for (const auto& o_ref : o_doc.list_ability_refs) {
        const std::string s_key = selection_key(o_doc, o_ref.first, o_ref.second);
        const bool is_selected = p_state->selections.count(s_key) && p_state->selections[s_key];
        GtkWidget* p_check =
            gtk_check_button_new_with_label((o_ref.first + " · " + o_ref.second).c_str());
        gtk_check_button_set_active(GTK_CHECK_BUTTON(p_check), is_selected);
        g_object_set_data_full(G_OBJECT(p_check), "selection-key", g_strdup(s_key.c_str()), g_free);
        g_signal_connect(p_check, "toggled", G_CALLBACK(+[](GtkCheckButton* p_button, gpointer p_data) {
            auto* p_state = static_cast<app_state_o*>(p_data);
            const char* p_key = static_cast<const char*>(
                g_object_get_data(G_OBJECT(p_button), "selection-key"));
            if (nullptr != p_key) {
                p_state->selections[p_key] = gtk_check_button_get_active(p_button);
                update_selection_label(p_state);
            }
        }), p_state);
        gtk_box_append(GTK_BOX(p_state->source_box), p_check);
    }
    gtk_stack_set_visible_child_name(GTK_STACK(p_state->stack), "source");
}

void on_library_row_activated(GtkListBox*, GtkListBoxRow* p_row, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (nullptr == p_row) {
        return;
    }
    const gint i_index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(p_row), "index"));
    show_source(p_state, i_index);
}

gboolean filter_library_filter(GtkListBoxRow* p_row, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    const gint i_index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(p_row), "index"));
    if (i_index < 0 || static_cast<size_t>(i_index) >= p_state->documents.size()) {
        return FALSE;
    }
    const std::string s_query = gtk_editable_get_text(GTK_EDITABLE(p_state->search));
    return intent::desktop_document_search(p_state->documents[static_cast<size_t>(i_index)],
                                           s_query)
               ? TRUE
               : FALSE;
}

void open_draft_editor(app_state_o* p_state) {
    p_state->has_draft = true;
    sync_fields_from_draft(p_state);
    gtk_stack_set_visible_child_name(GTK_STACK(p_state->stack), "draft");
}

void run_compose_selection(app_state_o* p_state, const std::map<std::string, int>& map_decisions);

struct conflict_ui_o {
    app_state_o* state = nullptr;
    GtkWindow* dialog = nullptr;
    std::vector<std::string> paths;
    std::vector<std::vector<int>> indices;
    std::vector<GtkWidget*> drops;
};

void on_conflict_ok(GtkButton* p_button, gpointer) {
    auto* p_ui = static_cast<conflict_ui_o*>(
        g_object_get_data(G_OBJECT(p_button), "conflict-ui"));
    std::map<std::string, int> map_decisions;
    if (nullptr != p_ui) {
        for (size_t i_index = 0; i_index < p_ui->drops.size(); ++i_index) {
            const guint i_selected =
                gtk_drop_down_get_selected(GTK_DROP_DOWN(p_ui->drops[i_index]));
            if (i_selected < p_ui->indices[i_index].size()) {
                map_decisions[p_ui->paths[i_index]] = p_ui->indices[i_index][i_selected];
            }
        }
        app_state_o* p_state = p_ui->state;
        GtkWindow* p_dialog = p_ui->dialog;
        delete p_ui;
        gtk_window_destroy(p_dialog);
        run_compose_selection(p_state, map_decisions);
    }
}

void run_compose_selection(app_state_o* p_state, const std::map<std::string, int>& map_decisions) {
    std::vector<std::string> list_sources;
    std::vector<intent::desktop_selection_item_o> list_selection;
    for (const auto& o_entry : p_state->selections) {
        if (!o_entry.second) {
            continue;
        }
        const size_t i_first = o_entry.first.find('|');
        const size_t i_second = o_entry.first.find('|', i_first + 1);
        if (std::string::npos == i_first || std::string::npos == i_second) {
            continue;
        }
        const std::string s_path = o_entry.first.substr(0, i_first);
        const std::string s_intent = o_entry.first.substr(i_first + 1, i_second - i_first - 1);
        const std::string s_ability = o_entry.first.substr(i_second + 1);
        if (std::find(list_sources.begin(), list_sources.end(), s_path) == list_sources.end()) {
            list_sources.push_back(s_path);
        }
        list_selection.push_back({s_path, s_intent, s_ability});
    }
    if (list_selection.empty()) {
        show_message(p_state, "Create draft", "Select at least one ability first.");
        return;
    }
    const std::string s_output = p_state->paths.s_data_home + "/linux-engram/drafts/draft.json";
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    auto o_decisions = std::make_shared<std::map<std::string, int>>(map_decisions);
    intent::desktop_cli_adapter_o o_adapter = p_state->adapter;
    run_async([o_result, o_adapter, list_sources, list_selection, o_decisions, s_output]() {
        intent::desktop_compose(o_adapter, list_sources, list_selection, *o_decisions, s_output,
                                *o_result);
    }, [p_state, o_result, s_output]() {
        if (!o_result->is_ok) {
            show_message(p_state, "Create draft", o_result->s_error.empty()
                                                       ? "The CLI could not compose the selection."
                                                       : o_result->s_error);
            return;
        }
        const intent::json_value_o* p_status = intent::json_object_get(o_result->json, "status");
        if (nullptr == p_status || intent::json_value_o::kind_e::string_value != p_status->kind) {
            show_message(p_state, "Create draft", "Unsupported compose response.");
            return;
        }
        if ("conflicts" == p_status->string_data) {
            GtkWidget* p_dialog = gtk_window_new();
            gtk_window_set_title(GTK_WINDOW(p_dialog), "Resolve conflicts");
            gtk_window_set_transient_for(GTK_WINDOW(p_dialog), p_state->window);
            gtk_window_set_modal(GTK_WINDOW(p_dialog), TRUE);
            gtk_window_set_default_size(GTK_WINDOW(p_dialog), 520, 360);
            GtkWidget* p_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
            gtk_widget_set_margin_top(p_box, 12);
            gtk_widget_set_margin_bottom(p_box, 12);
            gtk_widget_set_margin_start(p_box, 12);
            gtk_widget_set_margin_end(p_box, 12);
            const intent::json_value_o* p_conflicts =
                intent::json_object_get(o_result->json, "conflicts");
            auto* p_ui = new conflict_ui_o();
            p_ui->state = p_state;
            p_ui->dialog = GTK_WINDOW(p_dialog);
            if (nullptr != p_conflicts && intent::json_value_o::kind_e::array_value == p_conflicts->kind &&
                p_conflicts->array_data) {
                for (const intent::json_value_o& o_conflict : p_conflicts->array_data->items) {
                    const intent::json_value_o* p_path = intent::json_object_get(o_conflict, "path");
                    const intent::json_value_o* p_values = intent::json_object_get(o_conflict, "values");
                    const std::string s_path =
                        nullptr != p_path && intent::json_value_o::kind_e::string_value == p_path->kind
                            ? p_path->string_data
                            : std::string();
                    GtkWidget* p_label = gtk_label_new(s_path.c_str());
                    gtk_label_set_xalign(GTK_LABEL(p_label), 0.0f);
                    gtk_box_append(GTK_BOX(p_box), p_label);
                    GtkStringList* p_model = gtk_string_list_new(nullptr);
                    std::vector<int> list_source_indices;
                    if (nullptr != p_values && intent::json_value_o::kind_e::array_value == p_values->kind &&
                        p_values->array_data) {
                        for (const intent::json_value_o& o_value : p_values->array_data->items) {
                            const intent::json_value_o* p_source = intent::json_object_get(o_value, "source");
                            const intent::json_value_o* p_index = intent::json_object_get(o_value, "source_index");
                            const std::string s_source =
                                nullptr != p_source && intent::json_value_o::kind_e::string_value == p_source->kind
                                    ? p_source->string_data
                                    : std::string("source");
                            const int i_source =
                                nullptr != p_index && intent::json_value_o::kind_e::number_value == p_index->kind
                                    ? static_cast<int>(p_index->number_data)
                                    : 0;
                            gtk_string_list_append(p_model, s_source.c_str());
                            list_source_indices.push_back(i_source);
                        }
                    }
                    GtkWidget* p_drop = gtk_drop_down_new(G_LIST_MODEL(p_model), nullptr);
                    g_object_unref(p_model);
                    gtk_drop_down_set_selected(GTK_DROP_DOWN(p_drop), 0);
                    gtk_box_append(GTK_BOX(p_box), p_drop);
                    p_ui->drops.push_back(p_drop);
                    p_ui->paths.push_back(s_path);
                    p_ui->indices.push_back(list_source_indices);
                }
            }
            GtkWidget* p_ok = gtk_button_new_with_label("Use selected values");
            g_object_set_data(G_OBJECT(p_ok), "conflict-ui", p_ui);
            g_signal_connect(p_ok, "clicked", G_CALLBACK(on_conflict_ok), nullptr);
            gtk_box_append(GTK_BOX(p_box), p_ok);
            gtk_window_set_child(GTK_WINDOW(p_dialog), p_box);
            gtk_window_present(GTK_WINDOW(p_dialog));
            return;
        }
        if (!intent::file_system_read_text(s_output).is_ok) {
            show_message(p_state, "Create draft", "The composed draft was not written.");
            return;
        }
        const auto o_read = intent::file_system_read_text(s_output);
        intent::desktop_draft_from_manifest(s_output, o_read.s_content, p_state->draft);
        open_draft_editor(p_state);
    });
}

void on_compose_clicked(GtkButton*, gpointer p_data) {
    run_compose_selection(static_cast<app_state_o*>(p_data), {});
}

void on_search_changed(GtkSearchEntry* p_entry, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    (void)p_entry;
    gtk_list_box_invalidate_filter(GTK_LIST_BOX(p_state->library));
}

void on_validate_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        show_message(p_state, "Validate", "No draft is open.");
        return;
    }
    intent::desktop_draft_state_o o_draft = p_state->draft;
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const intent::desktop_cli_adapter_o o_adapter = p_state->adapter;
    run_async([o_draft, o_adapter, o_result]() mutable {
        intent::desktop_cli_validate(o_adapter, o_draft, *o_result);
    }, [p_state, o_draft, o_result]() {
        if (o_draft.validated_revision != p_state->draft.revision) {
            p_state->draft.s_status = "Needs validation";
        } else {
            p_state->draft.is_validated = o_draft.is_validated;
            p_state->draft.s_status = o_draft.s_status;
            p_state->draft.validated_revision = o_draft.validated_revision;
        }
        gtk_label_set_text(GTK_LABEL(p_state->status_label), p_state->draft.s_status.c_str());
        if (!o_result->is_ok && !o_result->s_error.empty()) {
            show_message(p_state, "Validation failed", o_result->s_error);
        }
    });
}

void on_json_changed(GtkTextBuffer*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft || p_state->updating) {
        return;
    }
    const std::string s_text = get_json_view_text(p_state);
    std::string s_error;
    p_state->draft.is_validated = false;
    p_state->draft.is_approved = false;
    intent::desktop_draft_apply_json(p_state->draft, s_text, s_error);
    p_state->draft.s_status = "Needs validation";
    gtk_label_set_text(GTK_LABEL(p_state->status_label), p_state->draft.s_status.c_str());
}

void on_title_changed(GtkEditable*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    update_draft_fields_from_json(p_state, true, false);
}

void on_required_toggled(GtkCheckButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    update_draft_fields_from_json(p_state, false, true);
}

void on_undo_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (p_state->has_draft && intent::desktop_draft_undo(p_state->draft)) {
        sync_fields_from_draft(p_state);
    }
}

void on_redo_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (p_state->has_draft && intent::desktop_draft_redo(p_state->draft)) {
        sync_fields_from_draft(p_state);
    }
}

void on_save_as_ready(GObject* p_source, GAsyncResult* p_result, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    GError* p_error = nullptr;
    GFile* p_file = gtk_file_dialog_save_finish(GTK_FILE_DIALOG(p_source), p_result, &p_error);
    if (nullptr != p_file) {
        gchar* p_path = g_file_get_path(p_file);
        if (nullptr != p_path) {
            const std::string s_path = p_path;
            const intent::desktop_draft_state_o o_draft = p_state->draft;
            auto o_error = std::make_shared<std::string>();
            auto is_ok = std::make_shared<bool>(false);
            const auto o_state = p_state;
            run_async([o_draft, s_path, o_error, is_ok]() {
                *is_ok = intent::desktop_draft_save_as(o_draft, s_path, *o_error);
            }, [o_state, s_path, o_error, is_ok]() {
                if (!*is_ok) {
                    show_message(o_state, "Save as", *o_error);
                    return;
                }
                o_state->draft.s_path = s_path;
                o_state->draft.is_dirty = false;
                o_state->draft.s_status = o_state->draft.is_validated ? "Valid" : "Saved draft";
                gtk_label_set_text(GTK_LABEL(o_state->status_label),
                                   o_state->draft.s_status.c_str());
            });
            g_free(p_path);
        }
        g_object_unref(p_file);
    }
    if (nullptr != p_error) {
        g_error_free(p_error);
    }
}

void on_save_as_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    GtkFileDialog* p_dialog = gtk_file_dialog_new();
    gtk_file_dialog_set_title(p_dialog, "Save draft as");
    gtk_file_dialog_set_initial_name(p_dialog, "intent.json");
    gtk_file_dialog_save(p_dialog, p_state->window, nullptr, on_save_as_ready, p_state);
    g_object_unref(p_dialog);
}

void show_cli_output(app_state_o* p_state, const char* p_title,
                     const intent::desktop_cli_result_o& o_result) {
    if (!o_result.is_ok) {
        show_message(p_state, p_title, o_result.s_error.empty()
                                             ? std::string("The command failed.")
                                             : o_result.s_error);
        return;
    }
    std::string s_text = o_result.s_output;
    if (o_result.json.object_data) {
        s_text = intent::json_write_compact(o_result.json);
    }
    show_message(p_state, p_title, s_text);
}

void on_discover_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    run_async([o_adapter, o_result]() {
        intent::desktop_cli_discover(o_adapter, *o_result);
    }, [p_state, o_result]() {
        show_cli_output(p_state, "Discovery", *o_result);
    });
}

void on_plan_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    const std::string s_manifest = p_state->draft.s_path;
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    run_async([o_adapter, s_manifest, o_result]() {
        intent::desktop_cli_plan_compare(o_adapter, s_manifest, "ubuntu", "fedora", *o_result);
    }, [p_state, o_result]() {
        show_cli_output(p_state, "Compare plans", *o_result);
    });
}

void on_check_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    const std::string s_manifest = p_state->draft.s_path;
    run_async([o_adapter, s_manifest, o_result]() {
        intent::desktop_cli_check(o_adapter, s_manifest, *o_result);
    }, [p_state, o_result]() {
        show_cli_output(p_state, "Checks", *o_result);
    });
}

void on_diff_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    const std::string s_manifest = p_state->draft.s_path;
    run_async([o_adapter, s_manifest, o_result]() {
        intent::desktop_cli_diff(o_adapter, s_manifest, *o_result);
    }, [p_state, o_result]() {
        show_cli_output(p_state, "Drift", *o_result);
    });
}

void on_export_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    const std::string s_output = p_state->paths.s_data_home + "/linux-engram/export.json";
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    const std::string s_manifest = p_state->draft.s_path;
    run_async([o_adapter, s_manifest, s_output, o_result]() {
        intent::desktop_cli_export(o_adapter, s_manifest, s_output, *o_result);
    }, [p_state, s_output, o_result]() {
        show_cli_output(p_state, "Export", *o_result);
    });
}

void on_import_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    const std::string s_input = p_state->paths.s_data_home + "/linux-engram/export.json";
    const std::string s_output = p_state->paths.s_data_home + "/linux-engram/imported.json";
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const auto o_adapter = p_state->adapter;
    run_async([o_adapter, s_input, s_output, o_result]() {
        intent::desktop_cli_import(o_adapter, s_input, s_input + ".sha256", s_output, *o_result);
    }, [p_state, o_result]() {
        show_cli_output(p_state, "Import", *o_result);
    });
}

void on_apply_clicked(GtkButton*, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    if (!p_state->has_draft) {
        return;
    }
    GtkWidget* p_dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(p_dialog), "Apply");
    gtk_window_set_transient_for(GTK_WINDOW(p_dialog), p_state->window);
    gtk_window_set_modal(GTK_WINDOW(p_dialog), TRUE);
    gtk_window_set_default_size(GTK_WINDOW(p_dialog), 480, 180);
    GtkWidget* p_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(p_box, 12);
    gtk_widget_set_margin_bottom(p_box, 12);
    gtk_widget_set_margin_start(p_box, 12);
    gtk_widget_set_margin_end(p_box, 12);
    GtkWidget* p_label = gtk_label_new(
        "Apply verifies the reviewed plan, starts with a fresh preview, and asks for confirmation.");
    gtk_label_set_wrap(GTK_LABEL(p_label), TRUE);
    gtk_box_append(GTK_BOX(p_box), p_label);
    GtkWidget* p_confirm = gtk_button_new_with_label("Preview and apply");
    gtk_box_append(GTK_BOX(p_box), p_confirm);
    gtk_window_set_child(GTK_WINDOW(p_dialog), p_box);
    const intent::desktop_draft_state_o o_draft = p_state->draft;
    const intent::desktop_cli_adapter_o o_adapter = p_state->adapter;
    auto o_result = std::make_shared<intent::desktop_cli_result_o>();
    const std::string s_plan = p_state->paths.s_runtime_dir + "/linux-engram/plan.json";
    const std::string s_report = p_state->paths.s_state_home + "/linux-engram/apply-report.json";
    g_object_set_data(G_OBJECT(p_confirm), "state", p_state);
    g_object_set_data(G_OBJECT(p_confirm), "dialog", p_dialog);
    g_object_set_data_full(G_OBJECT(p_confirm), "plan", g_strdup(s_plan.c_str()), g_free);
    g_object_set_data_full(G_OBJECT(p_confirm), "report", g_strdup(s_report.c_str()), g_free);
    g_object_set_data_full(G_OBJECT(p_confirm), "manifest",
                           g_strdup(o_draft.s_path.c_str()), g_free);
    g_signal_connect(p_confirm, "clicked", G_CALLBACK(+[](GtkButton* p_button, gpointer p_data) {
        auto* p_state = static_cast<app_state_o*>(p_data);
        const char* p_plan = static_cast<const char*>(g_object_get_data(G_OBJECT(p_button), "plan"));
        const char* p_report = static_cast<const char*>(g_object_get_data(G_OBJECT(p_button), "report"));
        const char* p_manifest = static_cast<const char*>(g_object_get_data(G_OBJECT(p_button), "manifest"));
        GtkWindow* p_dialog = GTK_WINDOW(g_object_get_data(G_OBJECT(p_button), "dialog"));
        gtk_window_destroy(p_dialog);
        auto o_preview = std::make_shared<intent::desktop_cli_result_o>();
        const auto o_adapter = p_state->adapter;
        const std::string s_plan = p_plan;
        const std::string s_report = p_report;
        const std::string s_manifest = p_manifest;
        run_async([o_adapter, s_manifest, s_plan, o_preview]() {
            intent::desktop_cli_apply_preview(o_adapter, s_manifest, "ubuntu", s_plan, *o_preview);
        }, [p_state, o_preview, o_adapter, s_manifest, s_plan, s_report]() {
            if (!o_preview->is_ok) {
                show_message(p_state, "Apply preview", o_preview->s_error);
                return;
            }
            auto o_apply = std::make_shared<intent::desktop_cli_result_o>();
            run_async([o_adapter, s_manifest, s_plan, s_report, o_apply]() {
                intent::desktop_cli_apply(o_adapter, s_manifest, s_plan, "ubuntu", s_report,
                                          *o_apply);
            }, [p_state, o_apply]() {
                show_cli_output(p_state, "Apply", *o_apply);
            });
        });
    }), p_state);
    gtk_window_present(GTK_WINDOW(p_dialog));
}

GtkWidget* make_button(const char* p_label, GCallback p_callback, app_state_o* p_state) {
    GtkWidget* p_button = gtk_button_new_with_label(p_label);
    if (nullptr != p_callback) {
        g_signal_connect(p_button, "clicked", p_callback, p_state);
    }
    return p_button;
}

void build_window(app_state_o* p_state) {
    p_state->window = GTK_WINDOW(gtk_application_window_new(p_state->application));
    gtk_window_set_title(p_state->window, "Linux Engram");
    gtk_window_set_default_size(p_state->window, 1000, 680);
    GtkWidget* p_header = gtk_header_bar_new();
    gtk_header_bar_pack_start(GTK_HEADER_BAR(p_header),
                              make_button("Open", G_CALLBACK(on_open_clicked), p_state));
    p_state->search = gtk_search_entry_new();
    gtk_widget_set_size_request(p_state->search, 220, -1);
    g_signal_connect(p_state->search, "search-changed", G_CALLBACK(on_search_changed), p_state);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(p_header), p_state->search);
    gtk_header_bar_pack_end(GTK_HEADER_BAR(p_header),
                            make_button("Create draft", G_CALLBACK(on_compose_clicked), p_state));
    gtk_header_bar_pack_end(GTK_HEADER_BAR(p_header),
                            make_button("Apply", G_CALLBACK(on_apply_clicked), p_state));
    gtk_header_bar_pack_end(GTK_HEADER_BAR(p_header),
                            make_button("Discover", G_CALLBACK(on_discover_clicked), p_state));
    gtk_window_set_titlebar(p_state->window, p_header);

    GtkWidget* p_root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_window_set_child(p_state->window, p_root);
    GtkWidget* p_toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Undo", G_CALLBACK(on_undo_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Redo", G_CALLBACK(on_redo_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Validate", G_CALLBACK(on_validate_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Save as", G_CALLBACK(on_save_as_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Plan", G_CALLBACK(on_plan_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Check", G_CALLBACK(on_check_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Diff", G_CALLBACK(on_diff_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Export", G_CALLBACK(on_export_clicked), p_state));
    gtk_box_append(GTK_BOX(p_toolbar), make_button("Import", G_CALLBACK(on_import_clicked), p_state));
    p_state->selection_label = gtk_label_new("0 selected");
    gtk_box_append(GTK_BOX(p_toolbar), p_state->selection_label);
    gtk_box_append(GTK_BOX(p_root), p_toolbar);

    GtkWidget* p_paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_widget_set_vexpand(p_paned, TRUE);
    gtk_box_append(GTK_BOX(p_root), p_paned);
    p_state->library = gtk_list_box_new();
    gtk_list_box_set_filter_func(GTK_LIST_BOX(p_state->library), filter_library_filter, p_state, nullptr);
    g_signal_connect(p_state->library, "row-activated", G_CALLBACK(on_library_row_activated), p_state);
    GtkWidget* p_library_scroll = gtk_scrolled_window_new();
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(p_library_scroll), p_state->library);
    gtk_widget_set_size_request(p_library_scroll, 240, -1);
    gtk_paned_set_start_child(GTK_PANED(p_paned), p_library_scroll);

    p_state->stack = gtk_stack_new();
    GtkWidget* p_source_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_top(p_source_page, 8);
    gtk_widget_set_margin_start(p_source_page, 8);
    gtk_widget_set_margin_end(p_source_page, 8);
    p_state->source_label = gtk_label_new("Open an engram to begin");
    gtk_label_set_xalign(GTK_LABEL(p_state->source_label), 0.0f);
    gtk_box_append(GTK_BOX(p_source_page), p_state->source_label);
    p_state->source_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_box_append(GTK_BOX(p_source_page), p_state->source_box);
    gtk_stack_add_titled(GTK_STACK(p_state->stack), p_source_page, "source", "Source");

    GtkWidget* p_draft_page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_margin_top(p_draft_page, 8);
    gtk_widget_set_margin_start(p_draft_page, 8);
    gtk_widget_set_margin_end(p_draft_page, 8);
    p_state->title_entry = gtk_entry_new();
    g_signal_connect(p_state->title_entry, "changed", G_CALLBACK(on_title_changed), p_state);
    GtkWidget* p_title_label = gtk_label_new("Title");
    gtk_label_set_xalign(GTK_LABEL(p_title_label), 0.0f);
    gtk_box_append(GTK_BOX(p_draft_page), p_title_label);
    gtk_box_append(GTK_BOX(p_draft_page), p_state->title_entry);
    p_state->required_check = gtk_check_button_new_with_label("Required");
    g_signal_connect(p_state->required_check, "toggled", G_CALLBACK(on_required_toggled), p_state);
    gtk_box_append(GTK_BOX(p_draft_page), p_state->required_check);
    p_state->status_label = gtk_label_new("Needs validation");
    gtk_label_set_xalign(GTK_LABEL(p_state->status_label), 0.0f);
    gtk_box_append(GTK_BOX(p_draft_page), p_state->status_label);
    p_state->json_view = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(p_state->json_view), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(p_state->json_view), GTK_WRAP_WORD_CHAR);
    GtkTextBuffer* p_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(p_state->json_view));
    g_signal_connect(p_buffer, "changed", G_CALLBACK(on_json_changed), p_state);
    GtkWidget* p_json_scroll = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(p_json_scroll, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(p_json_scroll), p_state->json_view);
    gtk_box_append(GTK_BOX(p_draft_page), p_json_scroll);
    gtk_stack_add_titled(GTK_STACK(p_state->stack), p_draft_page, "draft", "Draft");

    gtk_paned_set_end_child(GTK_PANED(p_paned), p_state->stack);
    gtk_paned_set_position(GTK_PANED(p_paned), 240);

    gtk_application_set_accels_for_action(p_state->application, "win.open", nullptr);
    (void)on_save_as_ready;
}

void on_activate(GtkApplication* p_application, gpointer p_data) {
    auto* p_state = static_cast<app_state_o*>(p_data);
    p_state->application = p_application;
    build_window(p_state);
    std::string s_error;
    (void)intent::desktop_prepare_directory(
        p_state->paths.s_runtime_dir + "/linux-engram", s_error);
    auto o_recover = std::make_shared<intent::desktop_draft_state_o>();
    auto o_found = std::make_shared<bool>(false);
    const auto o_paths = p_state->paths;
    run_async([o_paths, o_recover, o_found]() {
        std::string s_local_error;
        *o_found = intent::desktop_draft_recover(o_paths, *o_recover, s_local_error);
    }, [p_state, o_recover, o_found]() {
        if (*o_found) {
            p_state->draft = *o_recover;
            p_state->has_draft = true;
            open_draft_editor(p_state);
        }
        gtk_window_present(p_state->window);
    });
}

} // namespace

int main(int i_argument_count, char** p_arguments) {
    bool is_smoke = false;
    std::string s_open_path;
    for (int i_index = 1; i_index < i_argument_count; ++i_index) {
        const std::string s_argument = p_arguments[i_index];
        if ("--version" == s_argument || "-V" == s_argument) {
            std::printf("linux-engram-desktop 0.1\n");
            return 0;
        }
        if ("--smoke-test" == s_argument) {
            is_smoke = true;
            continue;
        }
        if (!s_argument.empty() && '-' != s_argument.front()) {
            s_open_path = s_argument;
        }
    }
    app_state_o o_state;
    o_state.paths = intent::desktop_paths_resolve();
    o_state.adapter = intent::desktop_cli_resolve(o_state.paths);
    GtkApplication* p_application =
        gtk_application_new("us.bannister.LinuxEngram", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(p_application, "activate", G_CALLBACK(on_activate), &o_state);
    if (!s_open_path.empty()) {
        open_document_path(&o_state, s_open_path);
    }
    int i_status = 0;
    if (is_smoke) {
        g_timeout_add(150, +[](gpointer p_data) -> gboolean {
            g_application_quit(G_APPLICATION(p_data));
            return G_SOURCE_REMOVE;
        }, p_application);
        i_status = g_application_run(G_APPLICATION(p_application), 1, p_arguments);
    } else {
        i_status = g_application_run(G_APPLICATION(p_application), i_argument_count, p_arguments);
    }
    g_object_unref(p_application);
    return i_status;
}
