#include <pebble.h>

#define DICTATION_BUFFER_SIZE 256

static Window *s_window;
static TextLayer *s_status_layer;
static TextLayer *s_result_layer;
#if defined(PBL_MICROPHONE)
static DictationSession *s_dictation_session;
static char s_transcription_buffer[DICTATION_BUFFER_SIZE];
#endif

static void prv_set_status(const char *text) {
  text_layer_set_text(s_status_layer, text);
}

#if defined(PBL_MICROPHONE)
static void prv_send_transcription(const char *text) {
  DictionaryIterator *iter;
  AppMessageResult result = app_message_outbox_begin(&iter);
  if (result != APP_MSG_OK) {
    prv_set_status("Outbox busy, try again");
    return;
  }
  dict_write_cstring(iter, MESSAGE_KEY_Transcription, text);
  app_message_outbox_send();
}

static void prv_dictation_session_callback(DictationSession *session, DictationSessionStatus status,
                                            char *transcription, void *context) {
  if (status == DictationSessionStatusSuccess) {
    if (transcription == NULL || transcription[0] == '\0') {
      // Empty transcript on an otherwise-successful session means the phone routed this
      // session's raw audio straight into the Index feed instead of transcribing it
      // on-device (see the ring feed intercept feature in the mobileapp repo) - there is no
      // text to echo back over AppMessage, so say so explicitly instead of showing nothing.
      text_layer_set_text(s_result_layer, "");
      prv_set_status("Sent to phone!");
      return;
    }
    strncpy(s_transcription_buffer, transcription, DICTATION_BUFFER_SIZE - 1);
    s_transcription_buffer[DICTATION_BUFFER_SIZE - 1] = '\0';
    text_layer_set_text(s_result_layer, s_transcription_buffer);
    prv_set_status("Sending to phone...");
    prv_send_transcription(s_transcription_buffer);
  } else {
    prv_set_status("Dictation failed");
  }
}
#endif

static void prv_select_click_handler(ClickRecognizerRef recognizer, void *context) {
#if defined(PBL_MICROPHONE)
  prv_set_status("Listening...");
  dictation_session_start(s_dictation_session);
#else
  prv_set_status("No mic on this watch");
#endif
}

static void prv_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
}

static void prv_inbox_received_handler(DictionaryIterator *iterator, void *context) {
  Tuple *result_tuple = dict_find(iterator, MESSAGE_KEY_Result);
  if (result_tuple) {
    text_layer_set_text(s_result_layer, result_tuple->value->cstring);
    prv_set_status("Reply from phone:");
  }
}

static void prv_inbox_dropped_handler(AppMessageResult reason, void *context) {
  prv_set_status("Message dropped");
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_status_layer = text_layer_create(GRect(0, 10, bounds.size.w, 40));
  text_layer_set_text_alignment(s_status_layer, GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_status_layer, GTextOverflowModeWordWrap);
  text_layer_set_text(s_status_layer, "Press SELECT to record");
  layer_add_child(window_layer, text_layer_get_layer(s_status_layer));

  s_result_layer = text_layer_create(GRect(0, 60, bounds.size.w, bounds.size.h - 60));
  text_layer_set_text_alignment(s_result_layer, GTextAlignmentCenter);
  text_layer_set_overflow_mode(s_result_layer, GTextOverflowModeWordWrap);
  layer_add_child(window_layer, text_layer_get_layer(s_result_layer));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_status_layer);
  text_layer_destroy(s_result_layer);
}

static void prv_init(void) {
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_click_config_provider);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });

#if defined(PBL_MICROPHONE)
  s_dictation_session = dictation_session_create(DICTATION_BUFFER_SIZE, prv_dictation_session_callback, NULL);
  // Disable the system's built-in "confirm transcription"/error dialogs so this app's own
  // window is the only UI shown for every outcome, including the empty-transcript success
  // case above - otherwise firmware shows its own generic error dialog when it gets a
  // successful-but-textless result, which looks like a failure even though it isn't one.
  dictation_session_enable_confirmation(s_dictation_session, false);
  dictation_session_enable_error_dialogs(s_dictation_session, false);
#endif

  app_message_register_inbox_received(prv_inbox_received_handler);
  app_message_register_inbox_dropped(prv_inbox_dropped_handler);
  app_message_open(256, 256);

  const bool animated = true;
  window_stack_push(s_window, animated);
}

static void prv_deinit(void) {
#if defined(PBL_MICROPHONE)
  dictation_session_destroy(s_dictation_session);
#endif
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
