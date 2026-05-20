#include <pebble.h>

#define BG_FRAME_COUNT 6
#define BG_INTERVAL_SEC 2

static Window *s_window;
static TextLayer *s_time_layer;
static TextLayer *s_date_layer;
static BitmapLayer *s_background_layer;
static GBitmap *s_background_bitmap = NULL;
static int s_frame_index = 0;
static int s_elapsed_sec = 0;

static const uint16_t s_resource_ids[BG_FRAME_COUNT] = {
  RESOURCE_ID_BG_1, RESOURCE_ID_BG_2, RESOURCE_ID_BG_3,
  RESOURCE_ID_BG_4, RESOURCE_ID_BG_5, RESOURCE_ID_BG_6
};

static void s_update_background(void) {
  if (s_background_bitmap != NULL) {
    gbitmap_destroy(s_background_bitmap);
  }

  s_background_bitmap = gbitmap_create_with_resource(s_resource_ids[s_frame_index % BG_FRAME_COUNT]);
  bitmap_layer_set_bitmap(s_background_layer, s_background_bitmap);
}

static void s_tick_handler(struct tm *t, TimeUnits units_changed) {
  time_t now = time(NULL);
  struct tm *tm_info = localtime(&now);
  static char time_buf[8];
  static char time_buf2[8];
  static char date_buf[32];

  if ((units_changed & SECOND_UNIT) != 0) {
    s_elapsed_sec++;
    time_t now2 = time(NULL);
    struct tm *t2 = localtime(&now2);
    int frame = (s_elapsed_sec % 2 == 0) ? 0 : 1;
    if (frame == 0) {
      snprintf(time_buf, sizeof(time_buf), "%02d:%02d", t2->tm_hour, t2->tm_min);
    } else {
      snprintf(time_buf, sizeof(time_buf), "%02d %02d", t2->tm_hour, t2->tm_min);
    }
    text_layer_set_text(s_time_layer, time_buf);
    if (s_elapsed_sec % BG_INTERVAL_SEC == 0) {
      s_frame_index++;
      s_update_background();
    }
  }
  if ((units_changed & MINUTE_UNIT) != 0) {
    s_elapsed_sec = 0;
    strftime(date_buf, sizeof(date_buf), "%B %d, %Y", tm_info);
    text_layer_set_text(s_date_layer, date_buf);
  }
}

static void s_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_frame_index = 0;
  s_update_background();

  s_background_layer = bitmap_layer_create(bounds);
  bitmap_layer_set_bitmap(s_background_layer, s_background_bitmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_background_layer));

  s_time_layer = text_layer_create(
    GRect(0, (bounds.size.h / 2) - 50, bounds.size.w, 60));
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);
  text_layer_set_font(s_time_layer, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_color(s_time_layer, GColorWhite);
  text_layer_set_background_color(s_time_layer, GColorClear);
  layer_add_child(window_layer, text_layer_get_layer(s_time_layer));

  s_date_layer = text_layer_create(
    GRect(0, (bounds.size.h / 2) + 30, bounds.size.w, 30));
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  text_layer_set_font(s_date_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
  text_layer_set_text_color(s_date_layer, GColorWhite);
  text_layer_set_background_color(s_date_layer, GColorClear);
  layer_add_child(window_layer, text_layer_get_layer(s_date_layer));
}

static void s_window_unload(Window *window) {
  if (s_background_bitmap != NULL) {
    gbitmap_destroy(s_background_bitmap);
  }
  bitmap_layer_destroy(s_background_layer);
  text_layer_destroy(s_time_layer);
  text_layer_destroy(s_date_layer);
}

int main(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = s_window_load,
    .unload = s_window_unload,
  });
  window_stack_push(s_window, false);

  tick_timer_service_subscribe(SECOND_UNIT, s_tick_handler);

  app_event_loop();

  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}
