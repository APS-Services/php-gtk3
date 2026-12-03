
#include "GtkMessageDialog.h"

/**
 * Constructor
 */
GtkMessageDialog_::GtkMessageDialog_() = default;

/**
 * Destructor
 */
GtkMessageDialog_::~GtkMessageDialog_() = default;

void GtkMessageDialog_::__construct(Php::Parameters &parameters) {
  // Arguments left out are null (no parent, 0, INFO, NONE, ""); reading past the end was undefined
  parameters.resize(5);

  Php::Value object_parent = parameters[0];
  GtkWindow *parent = nullptr;
  if (object_parent.instanceOf("GtkWindow")) {
    GtkWindow_ *phpgtk_parent = (GtkWindow_ *)object_parent.implementation();
    parent = GTK_WINDOW(phpgtk_parent->get_instance());
  }

  int int_flags = (int)parameters[1];
  GtkDialogFlags flags = (GtkDialogFlags)int_flags;

  int int_type = (int)parameters[2];
  GtkMessageType type = (GtkMessageType)int_type;

  int int_buttons = (int)parameters[3];
  GtkButtonsType buttons = (GtkButtonsType)int_buttons;

  std::string s_message = parameters[4];

  // The PHP text is the message, never a printf format: a "%" in it must show as it is
  instance = (gpointer *)gtk_message_dialog_new(parent, flags, type, buttons, "%s",
                                                s_message.c_str());
}

Php::Value GtkMessageDialog_::new_with_markup(Php::Parameters &parameters) {
  GtkMessageDialog_ *messagedialog = new GtkMessageDialog_();
  parameters.resize(5);

  Php::Value object_parent = parameters[0];
  GtkWindow *parent = nullptr;
  if (object_parent.instanceOf("GtkWindow")) {
    GtkWindow_ *phpgtk_parent = (GtkWindow_ *)object_parent.implementation();
    parent = GTK_WINDOW(phpgtk_parent->get_instance());
  }

  int int_flags = (int)parameters[1];
  GtkDialogFlags flags = (GtkDialogFlags)int_flags;

  int int_type = (int)parameters[2];
  GtkMessageType type = (GtkMessageType)int_type;

  int int_buttons = (int)parameters[3];
  GtkButtonsType buttons = (GtkButtonsType)int_buttons;

  std::string s_markup = parameters[4];

  // No format, then set_markup(): GTK's way to take markup as it is (a format argument is escaped)
  gpointer *l_instance =
      (gpointer *)gtk_message_dialog_new_with_markup(parent, flags, type, buttons, nullptr);
  gtk_message_dialog_set_markup(GTK_MESSAGE_DIALOG(l_instance), s_markup.c_str());

  messagedialog->set_instance(l_instance);
  return Php::Object("GtkMessageDialog", messagedialog);
}

void GtkMessageDialog_::set_markup(Php::Parameters &parameters) {
  std::string s_str = parameters[0];
  gchar *str = (gchar *)s_str.c_str();

  gtk_message_dialog_set_markup(GTK_MESSAGE_DIALOG(instance), str);
}

void GtkMessageDialog_::format_secondary_text(Php::Parameters &parameters) {
  std::string s_text = parameters[0];

  // The PHP text is the secondary text, never a printf format
  gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(instance), "%s", s_text.c_str());
}

void GtkMessageDialog_::format_secondary_markup(Php::Parameters &parameters) {
  std::string s_markup = parameters[0];

  // The PHP markup is the secondary markup, never a printf format
  gtk_message_dialog_format_secondary_markup(GTK_MESSAGE_DIALOG(instance), "%s", s_markup.c_str());
}

Php::Value GtkMessageDialog_::get_message_area() {
  gpointer *ret = (gpointer *)gtk_message_dialog_get_message_area(GTK_MESSAGE_DIALOG(instance));

  // GtkWidget_ *return_parsed = new GtkWidget_();
  // return_parsed->set_instance((gpointer *)ret);
  // return Php::Object("GtkWidget", return_parsed);
  return cobject_to_phpobject(ret);
}
