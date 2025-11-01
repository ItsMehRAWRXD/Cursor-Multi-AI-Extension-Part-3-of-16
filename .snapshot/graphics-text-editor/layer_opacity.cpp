#include "graphics_wrapper.h"

struct LayerSettings {
    Color background = {0.1f, 0.1f, 0.1f, 0.8f};
    Color text = {1.0f, 1.0f, 1.0f, 1.0f};
    Color cursor = {1.0f, 1.0f, 1.0f, 1.0f};
    Color selection = {0.3f, 0.5f, 0.8f, 0.4f};
    Color line_highlight = {0.2f, 0.2f, 0.2f, 0.3f};
} layers;

void GraphicsWrapper::render_with_layers() {
    // Background layer
    drawRect({0, 0, (float)width, (float)height}, layers.background);
    
    // Line highlight layer
    if (current_line >= 0) {
        highlightLine(current_line, line_height, layers.line_highlight);
    }
    
    // Selection layer
    if (selection_active) {
        drawSelection(selection_rect, layers.selection);
    }
    
    // Text layer
    for (auto& line : text_lines) {
        drawText(line.text, line.pos, layers.text);
    }
    
    // Cursor layer
    if (cursor_visible) {
        drawCursor(cursor_pos, line_height, layers.cursor);
    }
}

void GraphicsWrapper::set_background_opacity(float opacity) {
    layers.background.a = opacity;
}

void GraphicsWrapper::set_text_opacity(float opacity) {
    layers.text.a = opacity;
}

void GraphicsWrapper::set_selection_opacity(float opacity) {
    layers.selection.a = opacity;
}