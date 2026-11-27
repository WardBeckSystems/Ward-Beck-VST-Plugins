#include "SharedGraphicsCore.hpp"
#include "ModuleGuiLayouts.hpp"
#include <cairo/cairo-svg.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <algorithm>

namespace wbs::gui {

namespace {

void setColor(cairo_t* cr, const Color& c) {
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
}

void drawScrew(cairo_t* cr, float cx, float cy, float r, bool photoRealistic = true, bool isPushed = false, bool isSignalActive = false) {
    cairo_new_path(cr);
    if (photoRealistic) {
        // Glowing signal path aura when active
        if (isSignalActive) {
            cairo_pattern_t* glow = cairo_pattern_create_radial(cx, cy, r * 0.6, cx, cy, r + 7.0);
            cairo_pattern_add_color_stop_rgba(glow, 0.0, 0.0, 0.90, 0.46, 0.85);
            cairo_pattern_add_color_stop_rgba(glow, 0.7, 0.0, 0.90, 0.46, 0.30);
            cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.0, 0.90, 0.46, 0.0);
            cairo_set_source(cr, glow);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, r + 7.0, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);
        }

        const float depthOffset = isPushed ? 1.0f : 0.0f;
        cairo_pattern_t* pat = cairo_pattern_create_radial(cx - r * 0.3 + depthOffset, cy - r * 0.3 + depthOffset, 1.0, cx, cy, r);
        if (isPushed) {
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.60, 0.63, 0.66, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 0.6, 0.32, 0.35, 0.38, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.10, 0.11, 0.13, 1.0);
        } else {
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.88, 0.90, 0.92, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 0.6, 0.45, 0.48, 0.52, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.18, 0.20, 0.22, 1.0);
        }
        cairo_set_source(cr, pat);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + depthOffset * 0.5f, cy + depthOffset * 0.5f, r, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);

        // Slotted head (rotates when pushed or active)
        const double slotAngle = isSignalActive ? (M_PI * 0.35) : (M_PI * 0.12);
        const float dx = r * 0.68f * std::cos(slotAngle);
        const float dy = r * 0.68f * std::sin(slotAngle);
        cairo_set_source_rgba(cr, 0.06, 0.06, 0.08, 0.95);
        cairo_set_line_width(cr, isPushed ? 1.6 : 1.3);
        cairo_move_to(cr, cx - dx, cy - dy);
        cairo_line_to(cr, cx + dx, cy + dy);
        cairo_stroke(cr);
    } else {
        // Manual/CAD drawing screw representation (matching M436L recall.dxf)
        if (isSignalActive) {
            cairo_set_line_width(cr, 1.3);
            cairo_set_source_rgba(cr, 0.85, 0.18, 0.18, 0.95); // CAD Red active ring
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, r + 4.5f, 0, 2 * M_PI);
            cairo_stroke(cr);
        }
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
        cairo_stroke(cr);
        const double slotAngle = isSignalActive ? (M_PI * 0.35) : 0.0;
        const float dx = r * 0.7f * std::cos(slotAngle);
        const float dy = r * 0.7f * std::sin(slotAngle);
        cairo_move_to(cr, cx - dx, cy - dy);
        cairo_line_to(cr, cx + dx, cy + dy);
        cairo_stroke(cr);
    }
    cairo_new_path(cr);
}

void drawRackEarSlot(cairo_t* cr, float x, float y, float w, float h, bool photoRealistic = true) {
    if (photoRealistic) {
        cairo_set_source_rgba(cr, 0.06, 0.06, 0.08, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.35, 0.38, 0.42, 0.8);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);
    }
}

} // anonymous namespace

void SharedGraphicsCore::drawConsoleChassis(
    cairo_t* cr,
    float width,
    float height,
    const char* title,
    const char* subtitle,
    const char* modelCode,
    AestheticTheme theme,
    bool isBottomScrewPushed,
    bool isSignalPathActive)
{
    const bool isExplicitRackmount = (modelCode && (
        std::strcmp(modelCode, "M7880") == 0 ||
        std::strcmp(modelCode, "POD22") == 0 ||
        std::strcmp(modelCode, "POD22A") == 0 ||
        std::strcmp(modelCode, "R6400") == 0 ||
        std::strcmp(modelCode, "AMS8") == 0 ||
        std::strcmp(modelCode, "AMS8-2") == 0 ||
        std::strcmp(modelCode, "AMS8-1") == 0 ||
        std::strcmp(modelCode, "M7880") == 0 ||
        std::strcmp(modelCode, "XTM4") == 0 ||
        std::strcmp(modelCode, "XTM51") == 0 ||
        std::strcmp(modelCode, "XTM32") == 0 ||
        std::strcmp(modelCode, "XTM64") == 0));
    const bool isExplicitComposite = (modelCode && (std::strcmp(modelCode, "STRIP") == 0 || std::strcmp(modelCode, "M472") == 0));
    const bool isCompositeConsole = isExplicitComposite;
    const bool isRackmount = isExplicitRackmount || (!isCompositeConsole && height <= 360.0f && width >= 600.0f);
    const bool isSingleModule = !isCompositeConsole && !isRackmount;

    if (modelCode && std::strcmp(modelCode, "R257") == 0) {
        drawR257TurretPanel(cr, width, height, false, false, false, -6.0f, 0.0f, 0, false, 0.62f, theme);
        return;
    }

    if (modelCode && std::strcmp(modelCode, "M405D") == 0) {
        drawM405DPanel(cr, width, height, 0.74f, 0.52f, 0.0f, 0, 0, false, 0.0f, theme);
        return;
    }

    if (modelCode && std::strcmp(modelCode, "M466") == 0) {
        return;
    }

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // -------------------------------------------------------------
        // PHOTO-REALISTIC VINTAGE BROADCAST HARDWARE SKIN
        // -------------------------------------------------------------
        // 1. Brushed Studio Grey/Charcoal Enamel (#222428 to #18191D)
        cairo_pattern_t* bgPat = cairo_pattern_create_linear(0, 0, 0, height);
        cairo_pattern_add_color_stop_rgba(bgPat, 0.0, 0.18, 0.19, 0.22, 1.0);
        cairo_pattern_add_color_stop_rgba(bgPat, 0.4, 0.14, 0.15, 0.17, 1.0);
        cairo_pattern_add_color_stop_rgba(bgPat, 0.8, 0.12, 0.13, 0.15, 1.0);
        cairo_pattern_add_color_stop_rgba(bgPat, 1.0, 0.09, 0.10, 0.11, 1.0);
        cairo_set_source(cr, bgPat);
        cairo_rectangle(cr, 0, 0, width, height);
        cairo_fill(cr);
        cairo_pattern_destroy(bgPat);

        // Subtle horizontal brushed metal grain
        cairo_set_line_width(cr, 1.0);
        for (float y = 3.0f; y < height; y += 5.0f) {
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.016);
            cairo_move_to(cr, 2, y);
            cairo_line_to(cr, width - 2, y);
            cairo_stroke(cr);
        }

        // Heavy Chamfered 3D Bevel Edge
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.38, 0.40, 0.45, 1.0); // Top/Left highlight
        cairo_move_to(cr, 1, height - 1);
        cairo_line_to(cr, 1, 1);
        cairo_line_to(cr, width - 1, 1);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0); // Bottom/Right shadow
        cairo_move_to(cr, width - 1, 1);
        cairo_line_to(cr, width - 1, height - 1);
        cairo_line_to(cr, 1, height - 1);
        cairo_stroke(cr);

        if (isSingleModule) {
            // Check for M472 Authentic Channel Strip Silkscreen
            if (modelCode && std::strcmp(modelCode, "M472") == 0) {
                drawM472Silkscreen(cr, width, height, 25, theme);
                return;
            }

            // Single 7" x 1.6" Module (176 x 770)
            // Real 3D Chrome Mounting Screws at top and bottom center (matching M436L recall.dxf)
            drawScrew(cr, width * 0.5f, 14.0f, 5.0f, true);
            drawScrew(cr, width * 0.5f, height - 14.0f, 5.0f, true, isBottomScrewPushed, isSignalPathActive);

            // Silkscreen Header: "WBS" on left, Model code on right
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 16.0);
            setColor(cr, Palette::TextGold);
            cairo_move_to(cr, 18.0f, 44.0f);
            cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

            cairo_set_font_size(cr, 15.0);
            setColor(cr, Palette::TextWhite);
            char codeText[32];
            std::snprintf(codeText, sizeof(codeText), "%s", modelCode ? modelCode : "MOD");
            cairo_text_extents_t ext;
            cairo_text_extents(cr, codeText, &ext);
            cairo_move_to(cr, width - ext.width - 18.0f, 44.0f);
            cairo_show_text(cr, codeText);
        cairo_new_path(cr);

            // Fine gold dividing line under header
            cairo_set_line_width(cr, 1.0);
            setColor(cr, Palette::TextGold);
            cairo_move_to(cr, 16.0f, 54.0f);
            cairo_line_to(cr, width - 16.0f, 54.0f);
            cairo_stroke(cr);
        } else if (isRackmount) {
            // 19" Rackmount Faceplate (POD22, XTM-4)
            // Left and Right Rack Ears
            const float earW = 45.0f;
            cairo_set_source_rgba(cr, 0.12, 0.13, 0.15, 1.0);
            cairo_rectangle(cr, 0, 0, earW, height);
            cairo_rectangle(cr, width - earW, 0, earW, height);
            cairo_fill(cr);

            // Slotted mounting holes
            drawRackEarSlot(cr, 12.0f, 20.0f, 20.0f, 10.0f, true);
            drawRackEarSlot(cr, 12.0f, height - 30.0f, 20.0f, 10.0f, true);
            drawRackEarSlot(cr, width - 32.0f, 20.0f, 20.0f, 10.0f, true);
            drawRackEarSlot(cr, width - 32.0f, height - 30.0f, 20.0f, 10.0f, true);
            if (height >= 360.0f) {
                drawRackEarSlot(cr, 12.0f, height * 0.5f - 5.0f, 20.0f, 10.0f, true);
                drawRackEarSlot(cr, width - 32.0f, height * 0.5f - 5.0f, 20.0f, 10.0f, true);
            }

            // Header badge on left side
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 15.5);
            setColor(cr, Palette::TextGold);
            cairo_move_to(cr, 56.0f, 26.0f);
            cairo_show_text(cr, "WARD-BECK SYSTEMS");
        cairo_new_path(cr);

            cairo_set_font_size(cr, 13.0);
            setColor(cr, Palette::TextWhite);
            cairo_move_to(cr, 56.0f, height - 26.0f);
            cairo_show_text(cr, modelCode ? modelCode : "AUDIO MONITOR");
        cairo_new_path(cr);
        } else if (isCompositeConsole) {
            // Composite Modular Console Frame (4 bays of 176px each)
            const float bayWidth = 176.0f;
            const int numBays = static_cast<int>(width / bayWidth);
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.10, 1.0);

            for (int b = 1; b < numBays; ++b) {
                const float bx = b * bayWidth;
                // Dividing rail between bays
                cairo_move_to(cr, bx, 0);
                cairo_line_to(cr, bx, height);
                cairo_stroke(cr);

                // Highlight line next to rail
                cairo_set_source_rgba(cr, 0.32, 0.34, 0.38, 0.8);
                cairo_move_to(cr, bx + 1.0f, 0);
                cairo_line_to(cr, bx + 1.0f, height);
                cairo_stroke(cr);
                cairo_set_source_rgba(cr, 0.08, 0.08, 0.10, 1.0);
            }

            // Bay mounting screws at top and bottom of each bay
            for (int b = 0; b < numBays; ++b) {
                const float cx = b * bayWidth + bayWidth * 0.5f;
                drawScrew(cr, cx, 14.0f, 5.0f, true);
                drawScrew(cr, cx, height - 14.0f, 5.0f, true, isBottomScrewPushed, isSignalPathActive);
            }

            // Bay Headers
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 14.0);
            setColor(cr, Palette::TextGold);

            const char* bayTitles[] = { "PRE/FILT", "M462A EQ", "M466 COMP", "AUX / BUS", "P&G FADER" };
            for (int b = 0; b < numBays && b < 5; ++b) {
                const float bx = b * bayWidth;
                cairo_move_to(cr, bx + 18.0f, 44.0f);
                cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

                cairo_text_extents_t ext;
                cairo_text_extents(cr, bayTitles[b], &ext);
                setColor(cr, Palette::TextWhite);
                cairo_move_to(cr, bx + bayWidth - ext.width - 18.0f, 44.0f);
                cairo_show_text(cr, bayTitles[b]);
        cairo_new_path(cr);
                setColor(cr, Palette::TextGold);

                // Line
                cairo_move_to(cr, bx + 16.0f, 54.0f);
                cairo_line_to(cr, bx + bayWidth - 16.0f, 54.0f);
                cairo_stroke(cr);
            }
        }
    } else {
        // -------------------------------------------------------------
        // TECHNICAL MANUAL / CAD BLUEPRINT DRAWING MODE
        // (Clean Black & White Line Drawing Matching Service Manuals & DXF)
        // -------------------------------------------------------------
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0); // Pure clean white card-stock
        cairo_rectangle(cr, 0, 0, width, height);
        cairo_fill(cr);

        // Technical Drafting Border (1.5px crisp black)
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, width - 6, height - 6);
        cairo_stroke(cr);

        if (isSingleModule) {
            // Single 7" x 1.6" Module in Manual Mode
            // Top and bottom mounting screw circles with slot line (matching M436L recall.dxf)
            drawScrew(cr, width * 0.5f, 14.0f, 4.5f, false);
            drawScrew(cr, width * 0.5f, height - 14.0f, 4.5f, false, isBottomScrewPushed, isSignalPathActive);

            // Silkscreen "WBS" and Model Code (Clean technical Bell Gothic typography)
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 16.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_move_to(cr, 18.0f, 44.0f);
            cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

            cairo_set_font_size(cr, 15.0);
            char codeText[32];
            std::snprintf(codeText, sizeof(codeText), "%s", modelCode ? modelCode : "MOD");
            cairo_text_extents_t ext;
            cairo_text_extents(cr, codeText, &ext);
            cairo_move_to(cr, width - ext.width - 18.0f, 44.0f);
            cairo_show_text(cr, codeText);
        cairo_new_path(cr);

            // Dividing line matching DXF layer SILKSCREEN
            cairo_set_line_width(cr, 1.0);
            cairo_move_to(cr, 16.0f, 54.0f);
            cairo_line_to(cr, width - 16.0f, 54.0f);
            cairo_stroke(cr);
        } else if (isRackmount) {
            // 19" Rackmount Faceplate in Manual Mode
            drawRackEarSlot(cr, 12.0f, 20.0f, 20.0f, 10.0f, false);
            drawRackEarSlot(cr, 12.0f, height - 30.0f, 20.0f, 10.0f, false);
            drawRackEarSlot(cr, width - 32.0f, 20.0f, 20.0f, 10.0f, false);
            drawRackEarSlot(cr, width - 32.0f, height - 30.0f, 20.0f, 10.0f, false);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 15.5);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_move_to(cr, 56.0f, 26.0f);
            cairo_show_text(cr, "WARD-BECK SYSTEMS LTD. TORONTO");
        cairo_new_path(cr);

            cairo_set_font_size(cr, 13.0);
            cairo_move_to(cr, 56.0f, 150.0f);
            cairo_show_text(cr, modelCode ? modelCode : "AUDIO MONITOR");
            cairo_new_path(cr);
        } else if (isCompositeConsole) {
            // Composite Console in Manual Mode
            const float bayWidth = 176.0f;
            const int numBays = static_cast<int>(width / bayWidth);
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);

            for (int b = 1; b < numBays; ++b) {
                const float bx = b * bayWidth;
                cairo_move_to(cr, bx, 0);
                cairo_line_to(cr, bx, height);
                cairo_stroke(cr);
            }

            for (int b = 0; b < numBays; ++b) {
                const float cx = b * bayWidth + bayWidth * 0.5f;
                drawScrew(cr, cx, 14.0f, 4.5f, false);
                drawScrew(cr, cx, height - 14.0f, 4.5f, false);
            }

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 14.0);
            const char* bayTitles[] = { "PRE/FILT", "M462A EQ", "M466 COMP", "AUX / BUS", "P&G FADER" };
            for (int b = 0; b < numBays && b < 5; ++b) {
                const float bx = b * bayWidth;
                cairo_move_to(cr, bx + 18.0f, 44.0f);
                cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

                cairo_text_extents_t ext;
                cairo_text_extents(cr, bayTitles[b], &ext);
                cairo_move_to(cr, bx + bayWidth - ext.width - 18.0f, 44.0f);
                cairo_show_text(cr, bayTitles[b]);
        cairo_new_path(cr);

                cairo_move_to(cr, bx + 16.0f, 54.0f);
                cairo_line_to(cr, bx + bayWidth - 16.0f, 54.0f);
                cairo_stroke(cr);
            }
        }
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawThemeToggle(
    cairo_t* cr,
    const Rect& bounds,
    AestheticTheme theme)
{
    cairo_new_path(cr);
    const float bx = bounds.x;
    const float by = bounds.y;
    const float bw = bounds.w;
    const float bh = bounds.h;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 0.95);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        setColor(cr, Palette::TextGold);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_stroke(cr);

        // Realistic active indicator
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.5);
        setColor(cr, Palette::LedAmber);
        cairo_move_to(cr, bx + 6.0f, by + 15.0f);
        cairo_show_text(cr, "📷 REAL");
        cairo_new_path(cr);

        setColor(cr, Palette::TextDim);
        cairo_move_to(cr, bx + 64.0f, by + 15.0f);
        cairo_show_text(cr, "📐 CAD");
        cairo_new_path(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.5);
        cairo_set_source_rgba(cr, 0.5, 0.5, 0.5, 1.0);
        cairo_move_to(cr, bx + 6.0f, by + 15.0f);
        cairo_show_text(cr, "📷 REAL");
        cairo_new_path(cr);

        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 1.0);
        cairo_move_to(cr, bx + 64.0f, by + 15.0f);
        cairo_show_text(cr, "📐 CAD");
        cairo_new_path(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawWebRemoteBadge(
    cairo_t* cr,
    const Rect& bounds,
    AestheticTheme theme,
    const std::string& modelCode)
{
    cairo_new_path(cr);
    const float bx = bounds.x;
    const float by = bounds.y;
    const float bw = bounds.w;
    const float bh = bounds.h;
    if (bw <= 0.0f || bh <= 0.0f) return;

    std::string slug = modelCode;
    std::transform(slug.begin(), slug.end(), slug.begin(), [](unsigned char c){ return std::tolower(c); });
    if (slug.rfind("wbs_", 0) == 0) slug = slug.substr(4);

    std::string badgeText = "WEB: 127.0.0.1:8030";
    if (!slug.empty()) {
        badgeText += "/" + slug;
    }

    cairo_save(cr);

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Dark metallic chassis cutout with gold border
        cairo_set_source_rgba(cr, 0.06, 0.07, 0.09, 0.96);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_fill(cr);

        // Gold broadcast accent border
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.90, 0.72, 0.36, 0.85);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_stroke(cr);

        // Active Online Green LED
        const float dotX = bx + 8.0f;
        const float dotY = by + bh * 0.5f;
        cairo_new_sub_path(cr);
        cairo_arc(cr, dotX, dotY, 3.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.0, 0.95, 0.45, 1.0);
        cairo_fill(cr);

        // LED halo
        cairo_new_sub_path(cr);
        cairo_arc(cr, dotX, dotY, 5.0, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.0, 0.95, 0.45, 0.25);
        cairo_fill(cr);

        // URL Text
        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 0.95, 0.78, 0.45, 1.0); // Gold
        cairo_move_to(cr, bx + 15.0f, by + bh * 0.5f + 3.2f);
        cairo_show_text(cr, badgeText.c_str());
    } else {
        // Technical Manual Mode
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_rectangle(cr, bx, by, bw, bh);
        cairo_stroke(cr);

        const float dotX = bx + 8.0f;
        const float dotY = by + bh * 0.5f;
        cairo_new_sub_path(cr);
        cairo_arc(cr, dotX, dotY, 2.5, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, bx + 15.0f, by + bh * 0.5f + 3.2f);
        cairo_show_text(cr, badgeText.c_str());
    }

    cairo_restore(cr);
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawKnob(
    cairo_t* cr,
    const GuiKnobControl& knob,
    bool isHovered,
    bool isDragging,
    AestheticTheme theme)
{
    cairo_new_path(cr);
    const float cx = knob.centerX;
    const float cy = knob.centerY;
    const float r = knob.radius;

    const double normVal = std::clamp((knob.currentVal - knob.minVal) / (knob.maxVal - knob.minVal), 0.0, 1.0);
    const double minAngle = -0.75 * M_PI;
    const double maxAngle =  0.75 * M_PI;
    const double currentAngle = minAngle + normVal * (maxAngle - minAngle);

    const bool isElma = (knob.style == KnobStyle::WbsElmaRegular ||
                         knob.style == KnobStyle::WbsElmaWing ||
                         knob.style == KnobStyle::WbsElmaPointer);

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // -------------------------------------------------------------
        // PHOTO-REALISTIC HARDWARE KNOB (WBS-ELMA & DAVEN)
        // -------------------------------------------------------------
        // Drop Shadow
        cairo_pattern_t* shadowPat = cairo_pattern_create_radial(cx + 2.0, cy + 3.0, r * 0.6, cx + 2.0, cy + 3.0, r + 5.0);
        cairo_pattern_add_color_stop_rgba(shadowPat, 0.0, 0.0, 0.0, 0.0, 0.55);
        cairo_pattern_add_color_stop_rgba(shadowPat, 1.0, 0.0, 0.0, 0.0, 0.0);
        cairo_set_source(cr, shadowPat);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + 2.0, cy + 3.0, r + 5.0, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(shadowPat);

        if (knob.style == KnobStyle::MarconiWingedFluted) {
            // =========================================================
            // VINTAGE SOLID BLACK MARCONI FLUTED WINGED KNOB (M402, M406)
            // Authentic pure deep black phenolic / Bakelite (NOT dust grey)
            // =========================================================
            const float bodyR = r * 0.88f;
            const float wingLen = r * 0.45f;
            const float wingHalfW = r * 0.30f;
            const double pa = currentAngle - M_PI_2;
            const double perp = pa + M_PI_2;

            // 1. Pointer Wing (Cast phenolic triangular beak extending to panel marks)
            const float tipX = cx + (bodyR + wingLen) * std::cos(pa);
            const float tipY = cy + (bodyR + wingLen) * std::sin(pa);
            const float base1X = cx + bodyR * 0.55f * std::cos(pa) + wingHalfW * std::cos(perp);
            const float base1Y = cy + bodyR * 0.55f * std::sin(pa) + wingHalfW * std::sin(perp);
            const float base2X = cx + bodyR * 0.55f * std::cos(pa) - wingHalfW * std::cos(perp);
            const float base2Y = cy + bodyR * 0.55f * std::sin(pa) - wingHalfW * std::sin(perp);

            cairo_move_to(cr, tipX, tipY);
            cairo_line_to(cr, base1X, base1Y);
            cairo_line_to(cr, base2X, base2Y);
            cairo_close_path(cr);

            // Rich solid black phenolic gradient (pure black with subtle sheen)
            cairo_pattern_t* wingPat = cairo_pattern_create_linear(cx, cy, tipX, tipY);
            cairo_pattern_add_color_stop_rgba(wingPat, 0.0, 0.12, 0.12, 0.13, 1.0);
            cairo_pattern_add_color_stop_rgba(wingPat, 0.6, 0.06, 0.06, 0.07, 1.0);
            cairo_pattern_add_color_stop_rgba(wingPat, 1.0, 0.02, 0.02, 0.03, 1.0);
            cairo_set_source(cr, wingPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(wingPat);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.01, 0.01, 0.02, 1.0);
            cairo_stroke(cr);

            // 2. Ribbed Fluted Body (20 precision cast flutes)
            constexpr int flutes = 20;
            constexpr int steps = flutes * 6;
            const float fluteAmp = bodyR * 0.055f;

            cairo_new_sub_path(cr);
            for (int i = 0; i < steps; ++i) {
                const double t = (i / static_cast<double>(steps)) * 2.0 * M_PI;
                const double fr = bodyR + fluteAmp * std::cos(flutes * (t - currentAngle));
                const double px = cx + fr * std::cos(t);
                const double py = cy + fr * std::sin(t);
                if (i == 0) cairo_move_to(cr, px, py);
                else cairo_line_to(cr, px, py);
            }
            cairo_close_path(cr);

            // Deep authentic solid black Bakelite gradient
            cairo_pattern_t* bodyPat = cairo_pattern_create_radial(cx - bodyR * 0.35f, cy - bodyR * 0.35f, 1.0, cx, cy, bodyR);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.0, 0.18, 0.18, 0.20, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.45, 0.08, 0.08, 0.09, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 1.0, 0.02, 0.02, 0.03, 1.0);
            cairo_set_source(cr, bodyPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(bodyPat);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.01, 0.01, 0.02, 1.0);
            cairo_stroke(cr);

            // 3. Central Recess / Inner Concentric Ring
            const float recessR = bodyR * 0.60f;
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, recessR, 0, 2 * M_PI);
            cairo_pattern_t* recPat = cairo_pattern_create_radial(cx, cy, 1.0, cx, cy, recessR);
            cairo_pattern_add_color_stop_rgba(recPat, 0.0, 0.03, 0.03, 0.04, 1.0);
            cairo_pattern_add_color_stop_rgba(recPat, 0.85, 0.07, 0.07, 0.08, 1.0);
            cairo_pattern_add_color_stop_rgba(recPat, 1.0, 0.01, 0.01, 0.02, 1.0);
            cairo_set_source(cr, recPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(recPat);

            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 0.8);
            cairo_stroke(cr);

            // 4. Crisp White Pointer Line on Wing Ridge
            const float indR1 = bodyR * 0.35f;
            const float indR2 = bodyR + wingLen * 0.92f;
            cairo_set_line_width(cr, std::max(2.2f, r * 0.085f));
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            setColor(cr, isDragging ? Palette::LedAmber : Palette::IndicatorLine);
            cairo_move_to(cr, cx + indR1 * std::cos(pa), cy + indR1 * std::sin(pa));
            cairo_line_to(cr, cx + indR2 * std::cos(pa), cy + indR2 * std::sin(pa));
            cairo_stroke(cr);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
        } else if (knob.style == KnobStyle::MarconiInnerFluted) {
            // =========================================================
            // CONCENTRIC INNER MARCONI FLUTED KNOB (M402, M406)
            // Authentic pure deep black phenolic / Bakelite
            // =========================================================
            const float bodyR = r * 0.84f;
            const double pa = currentAngle - M_PI_2;

            // Ribbed Fluted Body (16 precision flutes)
            constexpr int flutes = 16;
            constexpr int steps = flutes * 6;
            const float fluteAmp = bodyR * 0.06f;

            cairo_new_sub_path(cr);
            for (int i = 0; i < steps; ++i) {
                const double t = (i / static_cast<double>(steps)) * 2.0 * M_PI;
                const double fr = bodyR + fluteAmp * std::cos(flutes * (t - currentAngle));
                const double px = cx + fr * std::cos(t);
                const double py = cy + fr * std::sin(t);
                if (i == 0) cairo_move_to(cr, px, py);
                else cairo_line_to(cr, px, py);
            }
            cairo_close_path(cr);

            cairo_pattern_t* bodyPat = cairo_pattern_create_radial(cx - bodyR * 0.35f, cy - bodyR * 0.35f, 1.0, cx, cy, bodyR);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.0, 0.18, 0.18, 0.20, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.5, 0.07, 0.07, 0.08, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 1.0, 0.02, 0.02, 0.03, 1.0);
            cairo_set_source(cr, bodyPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(bodyPat);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.01, 0.01, 0.02, 1.0);
            cairo_stroke(cr);

            // Flat Top Cap
            const float topR = bodyR * 0.72f;
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, topR, 0, 2 * M_PI);
            cairo_pattern_t* topPat = cairo_pattern_create_radial(cx - topR * 0.25f, cy - topR * 0.25f, 1.0, cx, cy, topR);
            cairo_pattern_add_color_stop_rgba(topPat, 0.0, 0.14, 0.14, 0.15, 1.0);
            cairo_pattern_add_color_stop_rgba(topPat, 0.7, 0.05, 0.05, 0.06, 1.0);
            cairo_pattern_add_color_stop_rgba(topPat, 1.0, 0.02, 0.02, 0.03, 1.0);
            cairo_set_source(cr, topPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(topPat);

            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 0.02, 0.02, 0.03, 1.0);
            cairo_stroke(cr);

            // Crisp White Indicator Line
            const float indR = topR * 0.90f;
            cairo_set_line_width(cr, std::max(2.0f, r * 0.09f));
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            setColor(cr, isDragging ? Palette::LedAmber : Palette::IndicatorLine);
            cairo_move_to(cr, cx, cy);
            cairo_line_to(cr, cx + indR * std::cos(pa), cy + indR * std::sin(pa));
            cairo_stroke(cr);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
        } else if (isElma) {
            // =========================================================
            // WBS-ELMA SWISS INSTRUMENTATION KNOB (OPEN-AIR SPEC)
            // =========================================================
            const float bodyR = r * 0.85f;
            const float lobeAmp = bodyR * 0.045f;
            const float capR = bodyR * 0.74f;
            constexpr int flutes = 18;
            constexpr int steps = flutes * 8;

            // Wing tabs (Variant: WBS-ELMA WING)
            if (knob.style == KnobStyle::WbsElmaWing) {
                const float wingLen = 0.20f * r;
                const float hw = 0.12f * r;
                for (int side : { 1, knob.dualWing ? -1 : 1 }) {
                    const double wa = currentAngle - M_PI_2 + (side == -1 ? M_PI : 0.0);
                    const double perp = wa + M_PI_2;
                    const float bx = cx + bodyR * std::cos(wa);
                    const float by = cy + bodyR * std::sin(wa);
                    const float ox = cx + (bodyR + wingLen) * std::cos(wa);
                    const float oy = cy + (bodyR + wingLen) * std::sin(wa);

                    cairo_set_source_rgba(cr, 0.10, 0.11, 0.13, 1.0);
                    cairo_move_to(cr, bx + hw * std::cos(perp), by + hw * std::sin(perp));
                    cairo_line_to(cr, ox + hw * 0.8f * std::cos(perp), oy + hw * 0.8f * std::sin(perp));
                    cairo_line_to(cr, ox - hw * 0.8f * std::cos(perp), oy - hw * 0.8f * std::sin(perp));
                    cairo_line_to(cr, bx - hw * std::cos(perp), by - hw * std::sin(perp));
                    cairo_close_path(cr);
                    cairo_fill(cr);

                    cairo_set_line_width(cr, 0.8);
                    cairo_set_source_rgba(cr, 0.28, 0.30, 0.34, 0.9);
                    cairo_stroke(cr);
                }
            }

            // Pointer Tip Triangle (Variant: WBS-ELMA POINTER)
            if (knob.style == KnobStyle::WbsElmaPointer) {
                const double pa = currentAngle - M_PI_2;
                const double perp = pa + M_PI_2;
                const float tipLen = 0.18f * r;
                const float hwBase = bodyR * 0.14f;
                const float ox = cx + (bodyR + lobeAmp + tipLen) * std::cos(pa);
                const float oy = cy + (bodyR + lobeAmp + tipLen) * std::sin(pa);
                const float b1x = cx + (bodyR + lobeAmp) * std::cos(pa) + hwBase * std::cos(perp);
                const float b1y = cy + (bodyR + lobeAmp) * std::sin(pa) + hwBase * std::sin(perp);
                const float b2x = cx + (bodyR + lobeAmp) * std::cos(pa) - hwBase * std::cos(perp);
                const float b2y = cy + (bodyR + lobeAmp) * std::sin(pa) - hwBase * std::sin(perp);

                cairo_set_source_rgba(cr, 0.10, 0.11, 0.13, 1.0);
                cairo_move_to(cr, ox, oy);
                cairo_line_to(cr, b1x, b1y);
                cairo_line_to(cr, b2x, b2y);
                cairo_close_path(cr);
                cairo_fill(cr);

                cairo_set_line_width(cr, 0.8);
                cairo_set_source_rgba(cr, 0.28, 0.30, 0.34, 0.9);
                cairo_stroke(cr);
            }

            // Procedural 18-Fluted Body Silhouette (Rotates with value)
            cairo_new_sub_path(cr);
            for (int i = 0; i < steps; ++i) {
                const double t = (i / static_cast<double>(steps)) * 2.0 * M_PI;
                const double fr = bodyR + lobeAmp * std::cos(flutes * (t - currentAngle));
                const double px = cx + fr * std::cos(t);
                const double py = cy + fr * std::sin(t);
                if (i == 0) cairo_move_to(cr, px, py);
                else cairo_line_to(cr, px, py);
            }
            cairo_close_path(cr);

            cairo_pattern_t* bodyPat = cairo_pattern_create_radial(cx - bodyR * 0.35f, cy - bodyR * 0.35f, 1.0, cx, cy, bodyR);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.0, 0.24, 0.26, 0.29, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 0.55, 0.12, 0.13, 0.15, 1.0);
            cairo_pattern_add_color_stop_rgba(bodyPat, 1.0, 0.05, 0.05, 0.06, 1.0);
            cairo_set_source(cr, bodyPat);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(bodyPat);

            cairo_set_line_width(cr, 0.9);
            cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
            cairo_stroke(cr);

            // Colored Cap Inset (OPEN-AIR ELMA Cap)
            const Color& cc = knob.capColor;
            cairo_pattern_t* capPat = cairo_pattern_create_radial(cx - capR * 0.30f, cy - capR * 0.35f, 1.0, cx, cy, capR);
            cairo_pattern_add_color_stop_rgba(capPat, 0.0, std::min(1.0, cc.r * 1.35), std::min(1.0, cc.g * 1.35), std::min(1.0, cc.b * 1.35), 1.0);
            cairo_pattern_add_color_stop_rgba(capPat, 0.6, cc.r, cc.g, cc.b, 1.0);
            cairo_pattern_add_color_stop_rgba(capPat, 1.0, cc.r * 0.65, cc.g * 0.65, cc.b * 0.65, 1.0);
            cairo_set_source(cr, capPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, capR, 0, 2 * M_PI);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(capPat);

            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 0.8);
            cairo_stroke(cr);

            // Glossy Specular Highlight Ellipse
            cairo_save(cr);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, capR - 1.0f, 0, 2 * M_PI);
            cairo_clip(cr);
            cairo_scale(cr, 1.0, 0.52);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx - capR * 0.20f, (cy - capR * 0.35f) / 0.52f, capR * 0.55f, 0, 2 * M_PI);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.22);
            cairo_fill(cr);
            cairo_restore(cr);

            // Precision Indicator Line on Cap (Black on yellow knobs, white on other colors)
            const bool isYellowCap = (cc.r > 0.70f && cc.g > 0.50f && cc.b < 0.50f);
            const float indR = capR * 0.92f;
            cairo_set_line_width(cr, std::max(2.0f, r * 0.08f));
            if (isYellowCap) {
                cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
            } else {
                setColor(cr, isDragging ? Palette::LedAmber : Palette::IndicatorLine);
            }
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, cx, cy);
            cairo_line_to(cr, cx + indR * std::cos(currentAngle - M_PI_2), cy + indR * std::sin(currentAngle - M_PI_2));
            cairo_stroke(cr);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
        } else {
            // =========================================================
            // DAVEN FLUTED BAKELITE WITH TURNED ALUMINUM SKIRT
            // =========================================================
            const float skirtR = r + 3.5f;
            cairo_pattern_t* skirtPat = cairo_pattern_create_radial(cx - skirtR * 0.3, cy - skirtR * 0.3, 1.0, cx, cy, skirtR);
            cairo_pattern_add_color_stop_rgba(skirtPat, 0.0, 0.90, 0.92, 0.94, 1.0);
            cairo_pattern_add_color_stop_rgba(skirtPat, 0.7, 0.65, 0.67, 0.70, 1.0);
            cairo_pattern_add_color_stop_rgba(skirtPat, 1.0, 0.40, 0.42, 0.45, 1.0);
            cairo_set_source(cr, skirtPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, skirtR, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(skirtPat);

            // Skirt Calibration Tick Marks
            const int tickCount = knob.isStepped ? static_cast<int>(knob.maxVal - knob.minVal + 1) : 11;
            for (int i = 0; i < tickCount; ++i) {
                const double tNorm = (tickCount > 1) ? (static_cast<double>(i) / (tickCount - 1)) : 0.0;
                const double a = minAngle + tNorm * (maxAngle - minAngle);
                const float tR1 = skirtR - 3.5f;
                const float tR2 = skirtR;

                cairo_set_line_width(cr, knob.isStepped ? 1.6 : 1.0);
                cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 0.9);
                cairo_move_to(cr, cx + tR1 * std::cos(a - M_PI_2), cy + tR1 * std::sin(a - M_PI_2));
                cairo_line_to(cr, cx + tR2 * std::cos(a - M_PI_2), cy + tR2 * std::sin(a - M_PI_2));
                cairo_stroke(cr);
            }

            // Daven Fluted Bakelite Cap
            const float innerR = r - 1.5f;
            cairo_pattern_t* bakePat = cairo_pattern_create_radial(cx - innerR * 0.35, cy - innerR * 0.35, 1.0, cx, cy, innerR);
            cairo_pattern_add_color_stop_rgba(bakePat, 0.0, 0.14, 0.14, 0.16, 1.0);
            cairo_pattern_add_color_stop_rgba(bakePat, 0.5, 0.06, 0.06, 0.07, 1.0);
            cairo_pattern_add_color_stop_rgba(bakePat, 1.0, 0.02, 0.02, 0.03, 1.0);
            cairo_set_source(cr, bakePat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, innerR, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(bakePat);

            // Fluted Grip Ridges
            cairo_set_line_width(cr, 1.3);
            for (int i = 0; i < 18; ++i) {
                const double fa = (i / 18.0) * 2.0 * M_PI;
                cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.45);
                cairo_move_to(cr, cx + (innerR - 3.5f) * std::cos(fa), cy + (innerR - 3.5f) * std::sin(fa));
                cairo_line_to(cr, cx + innerR * std::cos(fa), cy + innerR * std::sin(fa));
                cairo_stroke(cr);
            }

            // Indicator Line
            const float indR1 = innerR * 0.30f;
            const float indR2 = innerR * 0.95f;
            cairo_set_line_width(cr, isDragging ? 2.8 : 2.2);
            setColor(cr, isDragging ? Palette::LedAmber : Palette::IndicatorLine);
            cairo_move_to(cr, cx + indR1 * std::cos(currentAngle - M_PI_2), cy + indR1 * std::sin(currentAngle - M_PI_2));
            cairo_line_to(cr, cx + indR2 * std::cos(currentAngle - M_PI_2), cy + indR2 * std::sin(currentAngle - M_PI_2));
            cairo_stroke(cr);
        }

        // Labels
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.5);
        cairo_text_extents_t labelExt;
        cairo_text_extents(cr, knob.label.c_str(), &labelExt);
        setColor(cr, isHovered ? Palette::TextWhite : Palette::TextGold);
        cairo_move_to(cr, cx - labelExt.width / 2.0f, cy - r - 8.0f);
        cairo_show_text(cr, knob.label.c_str());

        if (!knob.label.empty() || !knob.unit.empty()) {
            char valStr[64];
            if (knob.unit.empty()) {
                std::snprintf(valStr, sizeof(valStr), "%.1f", knob.currentVal);
            } else {
                std::snprintf(valStr, sizeof(valStr), "%.1f %s", knob.currentVal, knob.unit.c_str());
            }
            cairo_set_font_size(cr, 10.5);
            cairo_text_extents_t valExt;
            cairo_text_extents(cr, valStr, &valExt);
            setColor(cr, isDragging ? Palette::LedAmber : Palette::TextWhite);
            cairo_move_to(cr, cx - valExt.width / 2.0f, cy + r + 13.0f);
            cairo_show_text(cr, valStr);
            cairo_new_path(cr);
        }
    } else {
        // -------------------------------------------------------------
        // TECHNICAL MANUAL / CAD BLUEPRINT DRAWING KNOB
        // (Matching M436L recall.dxf and M462A.jpg)
        // -------------------------------------------------------------
        cairo_new_path(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);

        // Outer concentric calibration circle
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r + 4.0f, 0, 2 * M_PI);
        cairo_stroke(cr);

        // Inner knob body circle (clean white fill, dark drafting stroke)
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r - 3.0f, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_fill_preserve(cr);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_stroke(cr);

        // If wing or pointer variant, draw vector outline without colour
        if (knob.style == KnobStyle::WbsElmaWing) {
            const float wingLen = 0.20f * r;
            const float hw = 0.12f * r;
            for (int side : { 1, knob.dualWing ? -1 : 1 }) {
                const double wa = currentAngle - M_PI_2 + (side == -1 ? M_PI : 0.0);
                const double perp = wa + M_PI_2;
                const float bx = cx + (r - 3.0f) * std::cos(wa);
                const float by = cy + (r - 3.0f) * std::sin(wa);
                const float ox = cx + (r - 3.0f + wingLen) * std::cos(wa);
                const float oy = cy + (r - 3.0f + wingLen) * std::sin(wa);

                cairo_move_to(cr, bx + hw * std::cos(perp), by + hw * std::sin(perp));
                cairo_line_to(cr, ox + hw * 0.8f * std::cos(perp), oy + hw * 0.8f * std::sin(perp));
                cairo_line_to(cr, ox - hw * 0.8f * std::cos(perp), oy - hw * 0.8f * std::sin(perp));
                cairo_line_to(cr, bx - hw * std::cos(perp), by - hw * std::sin(perp));
                cairo_close_path(cr);
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
                cairo_fill_preserve(cr);
                cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
                cairo_stroke(cr);
            }
        } else if (knob.style == KnobStyle::WbsElmaPointer) {
            const double pa = currentAngle - M_PI_2;
            const double perp = pa + M_PI_2;
            const float tipLen = 0.20f * r;
            const float hwBase = (r - 3.0f) * 0.15f;
            const float ox = cx + (r - 3.0f + tipLen) * std::cos(pa);
            const float oy = cy + (r - 3.0f + tipLen) * std::sin(pa);
            const float b1x = cx + (r - 3.0f) * std::cos(pa) + hwBase * std::cos(perp);
            const float b1y = cy + (r - 3.0f) * std::sin(pa) + hwBase * std::sin(perp);
            const float b2x = cx + (r - 3.0f) * std::cos(pa) - hwBase * std::cos(perp);
            const float b2y = cy + (r - 3.0f) * std::sin(pa) - hwBase * std::sin(perp);

            cairo_move_to(cr, ox, oy);
            cairo_line_to(cr, b1x, b1y);
            cairo_line_to(cr, b2x, b2y);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_stroke(cr);
        } else if (knob.style == KnobStyle::MarconiWingedFluted) {
            const double pa = currentAngle - M_PI_2;
            const double perp = pa + M_PI_2;
            const float bodyR = r * 0.88f;
            const float wingLen = r * 0.45f;
            const float wingHalfW = r * 0.30f;
            const float tipX = cx + (bodyR + wingLen) * std::cos(pa);
            const float tipY = cy + (bodyR + wingLen) * std::sin(pa);
            const float b1x = cx + bodyR * 0.55f * std::cos(pa) + wingHalfW * std::cos(perp);
            const float b1y = cy + bodyR * 0.55f * std::sin(pa) + wingHalfW * std::sin(perp);
            const float b2x = cx + bodyR * 0.55f * std::cos(pa) - wingHalfW * std::cos(perp);
            const float b2y = cy + bodyR * 0.55f * std::sin(pa) - wingHalfW * std::sin(perp);

            cairo_move_to(cr, tipX, tipY);
            cairo_line_to(cr, b1x, b1y);
            cairo_line_to(cr, b2x, b2y);
            cairo_close_path(cr);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_stroke(cr);
        }

        // Radial Calibration Ticks matching CAD DXF
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        const int tickCount = knob.isStepped ? static_cast<int>(knob.maxVal - knob.minVal + 1) : 11;
        for (int i = 0; i < tickCount; ++i) {
            const double tNorm = (tickCount > 1) ? (static_cast<double>(i) / (tickCount - 1)) : 0.0;
            const double a = minAngle + tNorm * (maxAngle - minAngle);
            const float tR1 = r + 4.0f;
            const float tR2 = r + 8.5f;

            cairo_set_line_width(cr, (i == 0 || i == tickCount - 1 || i == tickCount / 2) ? 1.5 : 1.0);
            cairo_move_to(cr, cx + tR1 * std::cos(a - M_PI_2), cy + tR1 * std::sin(a - M_PI_2));
            cairo_line_to(cr, cx + tR2 * std::cos(a - M_PI_2), cy + tR2 * std::sin(a - M_PI_2));
            cairo_stroke(cr);
        }

        // Bold Vector Pointer Line (Drawn without colour in CAD mode)
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, cx, cy);
        cairo_line_to(cr, cx + (r - 2.0f) * std::cos(currentAngle - M_PI_2), cy + (r - 2.0f) * std::sin(currentAngle - M_PI_2));
        cairo_stroke(cr);

        // Center hub dot
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, 3.0f, 0, 2 * M_PI);
        cairo_fill(cr);

        // Technical Drafting Typography (Monochrome black without colour)
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.5);
        cairo_text_extents_t labelExt;
        cairo_text_extents(cr, knob.label.c_str(), &labelExt);
        cairo_move_to(cr, cx - labelExt.width / 2.0f, cy - r - 8.0f);
        cairo_show_text(cr, knob.label.c_str());

        if (!knob.label.empty() || !knob.unit.empty()) {
            char valStr[64];
            if (knob.unit.empty()) {
                std::snprintf(valStr, sizeof(valStr), "%.1f", knob.currentVal);
            } else {
                std::snprintf(valStr, sizeof(valStr), "%.1f %s", knob.currentVal, knob.unit.c_str());
            }
            cairo_set_font_size(cr, 10.5);
            cairo_text_extents_t valExt;
            cairo_text_extents(cr, valStr, &valExt);
            cairo_move_to(cr, cx - valExt.width / 2.0f, cy + r + 13.0f);
            cairo_show_text(cr, valStr);
            cairo_new_path(cr);
        }
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawButton(
    cairo_t* cr,
    const GuiButtonControl& btn,
    bool isHovered,
    AestheticTheme theme)
{
    cairo_new_path(cr);
    const Rect& b = btn.bounds;

    if (btn.style == ButtonStyle::MomentaryPush) {
        const float btnR = std::min(b.w, b.h) * 0.42f;
        const float cx = b.x + b.w * 0.5f;
        const float cy = b.y + b.h * 0.5f;

        if (theme == AestheticTheme::PhotoRealisticHardware) {
            // Bezel (black knurled collar)
            cairo_pattern_t* bezPat = cairo_pattern_create_radial(cx - btnR * 0.25f, cy - btnR * 0.25f, 1.0, cx, cy, btnR + 3.0f);
            cairo_pattern_add_color_stop_rgba(bezPat, 0.0, 0.20, 0.20, 0.22, 1.0);
            cairo_pattern_add_color_stop_rgba(bezPat, 1.0, 0.04, 0.04, 0.05, 1.0);
            cairo_set_source(cr, bezPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, btnR + 3.0f, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(bezPat);

            // Button Cap (Ivory Cream Bakelite / Cast Phenolic)
            const Color& c = btn.ledColor;
            cairo_pattern_t* capPat = cairo_pattern_create_radial(cx - btnR * 0.30f, cy - btnR * 0.35f, 1.0, cx, cy, btnR);
            cairo_pattern_add_color_stop_rgba(capPat, 0.0, std::min(1.0, c.r * 1.15), std::min(1.0, c.g * 1.15), std::min(1.0, c.b * 1.15), 1.0);
            cairo_pattern_add_color_stop_rgba(capPat, 0.7, c.r, c.g, c.b, 1.0);
            cairo_pattern_add_color_stop_rgba(capPat, 1.0, c.r * 0.75, c.g * 0.75, c.b * 0.75, 1.0);
            cairo_set_source(cr, capPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, btnR, 0, 2 * M_PI);
            cairo_fill_preserve(cr);
            cairo_pattern_destroy(capPat);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 0.6);
            cairo_stroke(cr);

            // Red Pilot Jewel Lamp (drawn right below button if vertical space allows)
            const float lampR = 4.0f;
            const float lampY = cy + btnR + 8.0f;
            cairo_pattern_t* lampPat = cairo_pattern_create_radial(cx - 1.0f, lampY - 1.0f, 1.0, cx, lampY, lampR);
            if (btn.state) {
                cairo_pattern_add_color_stop_rgba(lampPat, 0.0, 1.0, 0.4, 0.4, 1.0);
                cairo_pattern_add_color_stop_rgba(lampPat, 0.6, 0.88, 0.08, 0.08, 1.0);
                cairo_pattern_add_color_stop_rgba(lampPat, 1.0, 0.45, 0.02, 0.02, 1.0);
                // Bloom
                cairo_pattern_t* glow = cairo_pattern_create_radial(cx, lampY, 1.0, cx, lampY, lampR * 3.0f);
                cairo_pattern_add_color_stop_rgba(glow, 0.0, 1.0, 0.2, 0.2, 0.6);
                cairo_pattern_add_color_stop_rgba(glow, 1.0, 1.0, 0.2, 0.2, 0.0);
                cairo_set_source(cr, glow);
                cairo_new_sub_path(cr);
                cairo_arc(cr, cx, lampY, lampR * 3.0f, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(glow);
            } else {
                cairo_pattern_add_color_stop_rgba(lampPat, 0.0, 0.35, 0.08, 0.08, 1.0);
                cairo_pattern_add_color_stop_rgba(lampPat, 1.0, 0.12, 0.02, 0.02, 1.0);
            }
            cairo_set_source(cr, lampPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, lampY, lampR, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(lampPat);

            // Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.5);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, btn.label.c_str(), &ext);
            setColor(cr, isHovered ? Palette::TextWhite : Palette::TextGold);
            cairo_move_to(cr, cx - ext.width / 2.0f, cy - btnR - 5.0f);
            cairo_show_text(cr, btn.label.c_str());
        } else {
            // CAD
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, btnR, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, btnR * 0.7f, 0, 2 * M_PI);
            cairo_stroke(cr);
            // Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, btn.label.c_str(), &ext);
            cairo_move_to(cr, cx - ext.width / 2.0f, cy + btnR + 12.0f);
            cairo_show_text(cr, btn.label.c_str());
        }
        cairo_new_path(cr);
        return;
    }

    if (btn.style == ButtonStyle::ToggleSwitch) {
        const float cx = b.x + b.w * 0.5f;
        const float cy = b.y + b.h * 0.5f;
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            // Chrome bat toggle switch
            // Threaded Bushing
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, 7.0f, 0, 2 * M_PI);
            cairo_set_source_rgba(cr, 0.18, 0.19, 0.22, 1.0);
            cairo_fill_preserve(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_stroke(cr);

            // Chrome Bat Lever
            const float batTipY = btn.state ? cy - 12.0f : cy + 12.0f;
            cairo_pattern_t* batPat = cairo_pattern_create_linear(cx - 3.0f, cy, cx + 3.0f, cy);
            cairo_pattern_add_color_stop_rgba(batPat, 0.0, 0.95, 0.96, 0.98, 1.0);
            cairo_pattern_add_color_stop_rgba(batPat, 0.5, 0.50, 0.52, 0.55, 1.0);
            cairo_pattern_add_color_stop_rgba(batPat, 1.0, 0.85, 0.87, 0.90, 1.0);
            cairo_set_source(cr, batPat);
            cairo_set_line_width(cr, 4.0);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
            cairo_move_to(cr, cx, cy);
            cairo_line_to(cr, cx, batTipY);
            cairo_stroke(cr);
            cairo_pattern_destroy(batPat);
            cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);

            // Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, btn.label.c_str(), &ext);
            setColor(cr, isHovered ? Palette::TextWhite : Palette::TextGold);
            cairo_move_to(cr, cx - ext.width / 2.0f, cy - 16.0f);
            cairo_show_text(cr, btn.label.c_str());
        } else {
            // CAD
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, 6.0f, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_move_to(cr, cx, cy);
            cairo_line_to(cr, cx, btn.state ? cy - 10.0f : cy + 10.0f);
            cairo_stroke(cr);
            // Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, btn.label.c_str(), &ext);
            cairo_move_to(cr, cx - ext.width / 2.0f, cy - 14.0f);
            cairo_show_text(cr, btn.label.c_str());
        }
        cairo_new_path(cr);
        return;
    }

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Cast Bezel
        cairo_set_source_rgba(cr, 0.06, 0.06, 0.07, 1.0);
        cairo_rectangle(cr, b.x, b.y, b.w, b.h);
        cairo_fill(cr);

        // Button Body (Recessed when pressed)
        cairo_pattern_t* pat = cairo_pattern_create_linear(b.x, b.y, b.x, b.y + b.h);
        if (btn.state) {
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.18, 0.20, 0.22, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.10, 0.11, 0.13, 1.0);
        } else {
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.30, 0.32, 0.36, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.18, 0.19, 0.22, 1.0);
        }
        cairo_set_source(cr, pat);
        cairo_rectangle(cr, b.x + 2, b.y + 2, b.w - 4, b.h - 4);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);

        // Internal Bulb Hotspot & Ambient Bloom
        const float ledX = b.x + 8.0f;
        const float ledY = b.y + b.h / 2.0f;
        const float ledR = 3.5f;

        if (btn.state) {
            cairo_pattern_t* glow = cairo_pattern_create_radial(ledX, ledY, 1.0, ledX, ledY, ledR * 2.5f);
            cairo_pattern_add_color_stop_rgba(glow, 0.0, btn.ledColor.r, btn.ledColor.g, btn.ledColor.b, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 1.0, btn.ledColor.r, btn.ledColor.g, btn.ledColor.b, 0.0);
            cairo_set_source(cr, glow);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ledX, ledY, ledR * 2.5f, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);

            setColor(cr, btn.ledColor);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ledX, ledY, ledR, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_source_rgba(cr, 0.15, 0.15, 0.18, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ledX, ledY, ledR, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        // Label
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.5);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, btn.label.c_str(), &ext);
        setColor(cr, isHovered ? Palette::TextWhite : (btn.state ? Palette::TextGold : Palette::TextDim));
        cairo_move_to(cr, b.x + 16.0f, b.y + (b.h + ext.height) / 2.0f - 1.0f);
        cairo_show_text(cr, btn.label.c_str());
        cairo_new_path(cr);
    } else {
        // Manual/CAD Button representation
        cairo_new_path(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, btn.state ? 0.88 : 0.98, btn.state ? 0.88 : 0.98, btn.state ? 0.88 : 0.98, 1.0);
        cairo_rectangle(cr, b.x, b.y, b.w, b.h);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, b.x, b.y, b.w, b.h);
        cairo_stroke(cr);

        if (btn.state) {
            // Little indicator dot on left
            cairo_new_sub_path(cr);
            cairo_arc(cr, b.x + 8.0f, b.y + b.h * 0.5f, 3.0f, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, btn.label.c_str(), &ext);
        cairo_move_to(cr, b.x + (b.w - ext.width) / 2.0f + (btn.state ? 4.0f : 0.0f), b.y + (b.h + ext.height) / 2.0f - 1.0f);
        cairo_show_text(cr, btn.label.c_str());
        cairo_new_path(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawFader(
    cairo_t* cr,
    const GuiFaderControl& fader,
    bool isHovered,
    bool isDragging,
    AestheticTheme theme)
{
    cairo_new_path(cr);
    const Rect& tb = fader.trackBounds;
    const float slotCenterX = tb.x + tb.w * 0.5f;
    const float slotTop = tb.y;
    const float slotBottom = tb.y + tb.h;

    const double normVal = std::clamp((fader.currentVal - fader.minVal) / (fader.maxVal - fader.minVal), 0.0, 1.0);
    const float thumbY = slotBottom - static_cast<float>(normVal) * (slotBottom - slotTop);

    // Calibrated Scale dB values (WBS Console Fader: 0 dB at top down to -80 / -∞ at bottom)
    struct ScalePoint {
        double db;
        const char* label;
        bool isMajor;
    };
    const ScalePoint kScale[] = {
        {   0.0, "0",   true  },
        {  -5.0, "5",   false },
        { -10.0, "10",  true  },
        { -15.0, "15",  false },
        { -20.0, "20",  true  },
        { -30.0, "30",  true  },
        { -40.0, "40",  true  },
        { -50.0, "50",  false },
        { -60.0, "60",  false },
        { -70.0, "70",  false },
        { -80.0, "∞",   true  }
    };

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // -------------------------------------------------------------
        // PHOTO-REALISTIC WARD-BECK SYSTEMS CONSOLE FADER (P&G / WBS CAP)
        // -------------------------------------------------------------
        // Fader slot recess with dust felt strip
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
        cairo_rectangle(cr, slotCenterX - 3.5f, slotTop, 7.0f, slotBottom - slotTop);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.27, 0.30, 0.8);
        cairo_rectangle(cr, slotCenterX - 3.5f, slotTop, 7.0f, slotBottom - slotTop);
        cairo_stroke(cr);

        // Felt inner slit
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.02, 0.02, 0.02, 1.0);
        cairo_move_to(cr, slotCenterX, slotTop + 2.0f);
        cairo_line_to(cr, slotCenterX, slotBottom - 2.0f);
        cairo_stroke(cr);

        // Precision Silkscreen dB Scale Marks (Both Left & Right of slot matching WBS faceplates)
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        for (const auto& sp : kScale) {
            const double sNorm = std::clamp((sp.db - fader.minVal) / (fader.maxVal - fader.minVal), 0.0, 1.0);
            const float sy = slotBottom - static_cast<float>(sNorm) * (slotBottom - slotTop);

            // Tick lines
            const float tickLen = sp.isMajor ? 7.0f : 4.0f;
            cairo_set_line_width(cr, sp.isMajor ? 1.3 : 0.8);
            setColor(cr, sp.isMajor ? Palette::TextGold : Palette::TextDim);

            // Left tick & label
            cairo_move_to(cr, slotCenterX - 6.0f - tickLen, sy);
            cairo_line_to(cr, slotCenterX - 6.0f, sy);
            cairo_stroke(cr);

            // Right tick
            cairo_move_to(cr, slotCenterX + 6.0f, sy);
            cairo_line_to(cr, slotCenterX + 6.0f + tickLen, sy);
            cairo_stroke(cr);

            if (sp.isMajor) {
                cairo_set_font_size(cr, 10.5);
                cairo_text_extents_t ext;
                cairo_text_extents(cr, sp.label, &ext);
                // Left silkscreen number
                cairo_move_to(cr, slotCenterX - 9.0f - tickLen - ext.width, sy + ext.height * 0.4f);
                cairo_show_text(cr, sp.label);
        cairo_new_path(cr);
                // Right silkscreen number
                cairo_move_to(cr, slotCenterX + 9.0f + tickLen, sy + ext.height * 0.4f);
                cairo_show_text(cr, sp.label);
        cairo_new_path(cr);
            }
        }

        // Fader Cap (Authentic WBS Cupped & Contoured Console Cap)
        const float capW = 44.0f;
        const float capH = 30.0f;
        const float capX = slotCenterX - capW * 0.5f;
        const float capY = thumbY - capH * 0.5f;

        // Drop shadow
        cairo_pattern_t* faderShadow = cairo_pattern_create_radial(slotCenterX + 2.0f, thumbY + 3.0f, 4.0f, slotCenterX + 2.0f, thumbY + 3.0f, 24.0f);
        cairo_pattern_add_color_stop_rgba(faderShadow, 0.0, 0.0, 0.0, 0.0, 0.65);
        cairo_pattern_add_color_stop_rgba(faderShadow, 1.0, 0.0, 0.0, 0.0, 0.0);
        cairo_set_source(cr, faderShadow);
        cairo_rectangle(cr, capX - 6.0f, capY - 6.0f, capW + 12.0f, capH + 12.0f);
        cairo_fill(cr);
        cairo_pattern_destroy(faderShadow);

        // Cap Outer Body (Classic WBS Teal/Slate Console Blue)
        cairo_pattern_t* capPat = cairo_pattern_create_linear(capX, capY, capX + capW, capY);
        capPat = cairo_pattern_create_linear(capX, capY, capX, capY + capH);
        capPat = cairo_pattern_create_linear(capX, capY, capX, capY + capH);
        cairo_pattern_add_color_stop_rgba(capPat, 0.0, 0.22, 0.52, 0.60, 1.0);
        cairo_pattern_add_color_stop_rgba(capPat, 0.35, 0.16, 0.42, 0.48, 1.0);
        cairo_pattern_add_color_stop_rgba(capPat, 0.70, 0.12, 0.34, 0.40, 1.0);
        cairo_pattern_add_color_stop_rgba(capPat, 1.0, 0.08, 0.24, 0.30, 1.0);
        cairo_set_source(cr, capPat);
        cairo_rectangle(cr, capX, capY, capW, capH);
        cairo_fill(cr);
        cairo_pattern_destroy(capPat);

        // Cupped Finger Cradle (Ergonomic Concave Dip in the center)
        const float cradleW = capW - 10.0f;
        const float cradleH = capH - 6.0f;
        const float cradleX = capX + 5.0f;
        const float cradleY = capY + 3.0f;

        cairo_pattern_t* dishPat = cairo_pattern_create_radial(slotCenterX, thumbY, 2.0f, slotCenterX, thumbY, cradleW * 0.6f);
        dishPat = cairo_pattern_create_radial(slotCenterX, thumbY, 2.0f, slotCenterX, thumbY, cradleW * 0.6f);
        cairo_pattern_add_color_stop_rgba(dishPat, 0.0, 0.06, 0.20, 0.25, 1.0);
        cairo_pattern_add_color_stop_rgba(dishPat, 0.7, 0.14, 0.38, 0.44, 1.0);
        cairo_pattern_add_color_stop_rgba(dishPat, 1.0, 0.25, 0.58, 0.66, 1.0);
        cairo_set_source(cr, dishPat);
        cairo_rectangle(cr, cradleX, cradleY, cradleW, cradleH);
        cairo_fill(cr);
        cairo_pattern_destroy(dishPat);

        // Horizontal Grip Serrations inside the cupped cradle
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.04, 0.14, 0.18, 0.75);
        for (float gy = cradleY + 4.0f; gy <= cradleY + cradleH - 4.0f; gy += 3.0f) {
            cairo_move_to(cr, cradleX + 3.0f, gy);
            cairo_line_to(cr, cradleX + cradleW - 3.0f, gy);
            cairo_stroke(cr);
        }

        // Bold White Center Indicator Line (traversing the cupped cradle)
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_move_to(cr, capX + 6.0f, thumbY);
        cairo_line_to(cr, capX + capW - 6.0f, thumbY);
        cairo_stroke(cr);

        // Cap Outer Bevel & Raised Cheeks
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.35, 0.70, 0.80, 0.7);
        cairo_rectangle(cr, capX, capY, capW, capH);
        cairo_stroke(cr);

        // Current dB readout below track
        char dbText[32];
        if (fader.currentVal <= -79.5f) {
            std::snprintf(dbText, sizeof(dbText), "-∞ dB");
        } else {
            std::snprintf(dbText, sizeof(dbText), "%.1f dB", fader.currentVal);
        }
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_text_extents_t dbExt;
        cairo_text_extents(cr, dbText, &dbExt);
        setColor(cr, isDragging ? Palette::LedAmber : Palette::TextWhite);
        cairo_move_to(cr, slotCenterX - dbExt.width * 0.5f, slotBottom + 16.0f);
        cairo_show_text(cr, dbText);
        cairo_new_path(cr);
    } else {
        // -------------------------------------------------------------
        // TECHNICAL MANUAL / CAD DRAWING FADER (Matching M436L recall.dxf)
        // -------------------------------------------------------------
        cairo_new_path(cr);
        // Clean vector slot line
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, slotCenterX, slotTop);
        cairo_line_to(cr, slotCenterX, slotBottom);
        cairo_stroke(cr);

        // Ticks & Bell Gothic numbers
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        for (const auto& sp : kScale) {
            const double sNorm = std::clamp((sp.db - fader.minVal) / (fader.maxVal - fader.minVal), 0.0, 1.0);
            const float sy = slotBottom - static_cast<float>(sNorm) * (slotBottom - slotTop);
            const float tickLen = sp.isMajor ? 8.0f : 4.0f;

            cairo_set_line_width(cr, sp.isMajor ? 1.2 : 0.8);
            cairo_move_to(cr, slotCenterX - tickLen, sy);
            cairo_line_to(cr, slotCenterX + tickLen, sy);
            cairo_stroke(cr);

            if (sp.isMajor) {
                cairo_set_font_size(cr, 10.5);
                cairo_text_extents_t ext;
                cairo_text_extents(cr, sp.label, &ext);
                // Left label
                cairo_move_to(cr, slotCenterX - 12.0f - ext.width, sy + ext.height * 0.4f);
                cairo_show_text(cr, sp.label);
        cairo_new_path(cr);
                // Right label
                cairo_move_to(cr, slotCenterX + 12.0f, sy + ext.height * 0.4f);
                cairo_show_text(cr, sp.label);
        cairo_new_path(cr);
            }
        }

        // Fader Thumb Cupped Contour in CAD Mode
        const float capW = 44.0f;
        const float capH = 30.0f;
        const float capX = slotCenterX - capW * 0.5f;
        const float capY = thumbY - capH * 0.5f;

        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
        cairo_rectangle(cr, capX, capY, capW, capH);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, capX, capY, capW, capH);
        cairo_stroke(cr);

        // Center line (Clean monochrome black in CAD mode)
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, capX, thumbY);
        cairo_line_to(cr, capX + capW, thumbY);
        cairo_stroke(cr);

        // Value text
        char dbText[32];
        std::snprintf(dbText, sizeof(dbText), "%.1f dB", fader.currentVal);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_text_extents_t dbExt;
        cairo_text_extents(cr, dbText, &dbExt);
        cairo_move_to(cr, slotCenterX - dbExt.width * 0.5f, slotBottom + 16.0f);
        cairo_show_text(cr, dbText);
        cairo_new_path(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawMeter57(
    cairo_t* cr,
    float x,
    float y,
    float w,
    float h,
    int vuSegments,
    int ppmDot,
    int peakDot,
    bool /*overload*/,
    AestheticTheme theme,
    bool drawScale)
{
    constexpr int kTotalSegments = 57;
    const bool isHorizontal = (w > h);

    // Bezel
    if (theme == AestheticTheme::PhotoRealisticHardware) {
        cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 0.98);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);
    } else {
        cairo_set_source_rgba(cr, 0.94, 0.94, 0.92, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);
    }

    if (isHorizontal) {
        const float segGap = (theme == AestheticTheme::PhotoRealisticHardware) ? 1.0f : 0.5f;
        const float segWidth = (w - (kTotalSegments - 1) * segGap) / kTotalSegments;

        for (int i = 0; i < kTotalSegments; ++i) {
            const float sx = x + i * (segWidth + segGap);

            Color segColor;
            if (i < 37) {
                segColor = Palette::LedGreen; // Up to 0 VU / -20 dBFS
            } else if (i < 54) {
                segColor = Palette::LedAmber; // Headroom
            } else {
                segColor = Palette::LedRed;   // Overload > -3 dBFS
            }

            const bool isVuActive = (i < vuSegments);
            const bool isPpmDot = (i == ppmDot);
            const bool isPeakDot = (i == peakDot);

            if (isVuActive || isPpmDot || isPeakDot) {
                setColor(cr, segColor);
                cairo_rectangle(cr, sx, y + 2, segWidth, h - 4);
                cairo_fill(cr);
            } else {
                if (theme == AestheticTheme::PhotoRealisticHardware) {
                    cairo_set_source_rgba(cr, segColor.r * 0.12, segColor.g * 0.12, segColor.b * 0.12, 0.4);
                } else {
                    cairo_set_source_rgba(cr, 0.82, 0.82, 0.80, 0.6);
                }
                cairo_rectangle(cr, sx, y + 2, segWidth, h - 4);
                cairo_fill(cr);
            }
        }

        // Scale Numbers & Precision Ticks (dB / dBFS / dBu)
        if (drawScale && w >= 240.0f) {
            struct ScalePt {
                int seg;
                const char* label;
                bool isMajor;
            };
            static const ScalePt kScalePts[] = {
                { 0, "-54", true },
                { 6, "-48", false },
                { 12, "-42", true },
                { 18, "-36", false },
                { 24, "-30", true },
                { 30, "-24", false },
                { 37, "-18", true }, // 0 VU reference!
                { 43, "-12", true },
                { 47, "-8", false },
                { 51, "-4", true },
                { 54, "0", true },
                { 56, "+4", true }
            };

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 7.5);
            for (const auto& pt : kScalePts) {
                const float px = x + pt.seg * (segWidth + segGap) + segWidth * 0.5f;
                cairo_set_line_width(cr, pt.isMajor ? 1.0 : 0.6);
                if (theme == AestheticTheme::PhotoRealisticHardware) {
                    if (pt.seg == 37) {
                        setColor(cr, Palette::LedAmber);
                    } else if (pt.seg >= 54) {
                        setColor(cr, Palette::LedRed);
                    } else {
                        setColor(cr, Palette::TextDim);
                    }
                } else {
                    cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
                }
                // Tick mark
                cairo_move_to(cr, px, y);
                cairo_line_to(cr, px, y - (pt.isMajor ? 4.0f : 2.5f));
                cairo_stroke(cr);

                // Digit label
                if (pt.isMajor) {
                    cairo_text_extents_t ext;
                    cairo_text_extents(cr, pt.label, &ext);
                    cairo_move_to(cr, px - ext.width * 0.5f, y - 5.5f);
                    cairo_show_text(cr, pt.label);
        cairo_new_path(cr);
                }
            }
        }
    } else {
        // Vertical Meter
        const float segGap = (theme == AestheticTheme::PhotoRealisticHardware) ? 1.0f : 0.5f;
        const float segHeight = (h - (kTotalSegments - 1) * segGap) / kTotalSegments;

        for (int i = 0; i < kTotalSegments; ++i) {
            const float sy = y + h - (i + 1) * (segHeight + segGap);

            Color segColor;
            if (i < 37) {
                segColor = Palette::LedGreen;
            } else if (i < 54) {
                segColor = Palette::LedAmber;
            } else {
                segColor = Palette::LedRed;
            }

            const bool isVuActive = (i < vuSegments);
            const bool isPpmDot = (i == ppmDot);
            const bool isPeakDot = (i == peakDot);

            if (isVuActive || isPpmDot || isPeakDot) {
                setColor(cr, segColor);
                cairo_rectangle(cr, x + 2, sy, w - 4, segHeight);
                cairo_fill(cr);
            } else {
                if (theme == AestheticTheme::PhotoRealisticHardware) {
                    cairo_set_source_rgba(cr, segColor.r * 0.12, segColor.g * 0.12, segColor.b * 0.12, 0.4);
                } else {
                    cairo_set_source_rgba(cr, 0.82, 0.82, 0.80, 0.6);
                }
                cairo_rectangle(cr, x + 2, sy, w - 4, segHeight);
                cairo_fill(cr);
            }
        }
    }
}

void SharedGraphicsCore::drawCorrelationBar(
    cairo_t* cr,
    float x,
    float y,
    float w,
    float h,
    int segmentIndex,
    AestheticTheme theme)
{
    const float segWidth = w / 7.0f;

    cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 0.95);
    cairo_rectangle(cr, x, y, w, h);
    cairo_fill(cr);

    for (int i = -3; i <= 3; ++i) {
        const float sx = x + (i + 3) * segWidth;
        const bool isActive = (i == segmentIndex);

        Color c = (i > 0) ? Palette::LedGreen : (i == 0 ? Palette::LedAmber : Palette::LedRed);
        if (isActive) {
            setColor(cr, c);
            cairo_rectangle(cr, sx + 1, y + 1, segWidth - 2, h - 2);
            cairo_fill(cr);
        } else {
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_set_source_rgba(cr, c.r * 0.2, c.g * 0.2, c.b * 0.2, 0.3);
            } else {
                cairo_set_source_rgba(cr, 0.8, 0.8, 0.8, 0.5);
            }
            cairo_rectangle(cr, sx + 1, y + 1, segWidth - 2, h - 2);
            cairo_fill(cr);
        }
    }

    // Phase Correlation Scale Markings & Digits
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 7.5);
    const char* corrLabels[7] = { "-1", "-0.6", "-0.3", "0", "+0.3", "+0.6", "+1" };
    for (int i = -3; i <= 3; ++i) {
        const float sx = x + (i + 3) * segWidth + segWidth * 0.5f;
        Color tc = (i > 0) ? Palette::LedGreen : (i == 0 ? Palette::TextGold : Palette::LedRed);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, (i == segmentIndex) ? tc : Palette::TextDim);
        } else {
            cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
        }
        cairo_text_extents_t ext;
        cairo_text_extents(cr, corrLabels[i + 3], &ext);
        cairo_move_to(cr, sx - ext.width * 0.5f, y + h + 8.5f);
        cairo_show_text(cr, corrLabels[i + 3]);
        cairo_new_path(cr);
    }
}

void SharedGraphicsCore::drawPod22Panel(
    cairo_t* cr,
    float w,
    float h,
    int podChannelMode,
    bool isConfigOpen,
    const float* vuLevels,
    const float* ppmLevels,
    const float* peakHoldLevels,
    const bool* stickyOverloads,
    float correlation,
    const PluginGuiModel& model,
    AestheticTheme theme)
{
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);
    podChannelMode = std::clamp(podChannelMode, 0, 3);

    float defaultVu[64] = { 0 };
    float defaultPpm[64] = { 0 };
    float defaultPeak[64] = { 0 };
    bool defaultSticky[64] = { false };
    if (!vuLevels) vuLevels = defaultVu;
    if (!ppmLevels) ppmLevels = defaultPpm;
    if (!peakHoldLevels) peakHoldLevels = defaultPeak;
    if (!stickyOverloads) stickyOverloads = defaultSticky;

    // 2. Mode Switcher Pills (2-CH, 5.1, 32, 64)
    const char* modeLabels[4] = { "2-CH", "5.1", "32 CH", "64 CH" };
    const Rect modeRects[4] = {
        { 450.0f, 12.0f, 60.0f, 22.0f },
        { 515.0f, 12.0f, 58.0f, 22.0f },
        { 578.0f, 12.0f, 64.0f, 22.0f },
        { 647.0f, 12.0f, 64.0f, 22.0f }
    };

    for (int i = 0; i < 4; ++i) {
        const auto& r = modeRects[i];
        const bool isActive = (podChannelMode == i);
        if (photoReal) {
            if (isActive) {
                cairo_set_source_rgba(cr, 0.22, 0.18, 0.08, 0.98);
                cairo_rectangle(cr, r.x, r.y, r.w, r.h);
                cairo_fill(cr);
                cairo_set_line_width(cr, 1.5);
                setColor(cr, Palette::TextGold);
                cairo_rectangle(cr, r.x, r.y, r.w, r.h);
                cairo_stroke(cr);
            } else {
                cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 0.90);
                cairo_rectangle(cr, r.x, r.y, r.w, r.h);
                cairo_fill(cr);
                cairo_set_line_width(cr, 1.0);
                cairo_set_source_rgba(cr, 0.32, 0.34, 0.38, 0.75);
                cairo_rectangle(cr, r.x, r.y, r.w, r.h);
                cairo_stroke(cr);
            }
            cairo_set_font_size(cr, 9.0);
            if (isActive) {
                setColor(cr, Palette::TextGold);
            } else {
                setColor(cr, Palette::TextDim);
            }
        } else {
            cairo_set_source_rgba(cr, isActive ? 0.85 : 0.98, isActive ? 0.85 : 0.98, isActive ? 0.85 : 0.98, 1.0);
            cairo_rectangle(cr, r.x, r.y, r.w, r.h);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
            cairo_rectangle(cr, r.x, r.y, r.w, r.h);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 9.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_text_extents_t ext;
        cairo_text_extents(cr, modeLabels[i], &ext);
        cairo_move_to(cr, r.x + (r.w - ext.width) * 0.5f, r.y + r.h * 0.5f + ext.height * 0.4f);
        cairo_show_text(cr, modeLabels[i]);
        cairo_new_path(cr);
    }

    // 2b. [ ↕ TALL ] / [ ↕ 1RU ] Height Toggle Pill (active when 32-CH mode is selected)
    if (podChannelMode == 2) {
        const Rect tallR = { 370.0f, 12.0f, 72.0f, 22.0f };
        const bool isCurrentlyTall = (h > 200.0f);
        const char* tallLabel = isCurrentlyTall ? "↕ 1RU" : "↕ TALL";
        if (photoReal) {
            cairo_set_source_rgba(cr, isCurrentlyTall ? 0.22 : 0.08, isCurrentlyTall ? 0.18 : 0.09, isCurrentlyTall ? 0.08 : 0.11, 0.95);
            cairo_rectangle(cr, tallR.x, tallR.y, tallR.w, tallR.h);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.2);
            setColor(cr, isCurrentlyTall ? Palette::TextGold : Palette::TextDim);
            cairo_rectangle(cr, tallR.x, tallR.y, tallR.w, tallR.h);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 8.5);
            setColor(cr, isCurrentlyTall ? Palette::TextGold : Palette::TextWhite);
        } else {
            cairo_set_source_rgba(cr, 0.95, 0.95, 0.95, 1.0);
            cairo_rectangle(cr, tallR.x, tallR.y, tallR.w, tallR.h);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
            cairo_rectangle(cr, tallR.x, tallR.y, tallR.w, tallR.h);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 8.5);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_text_extents_t tExt;
        cairo_text_extents(cr, tallLabel, &tExt);
        cairo_move_to(cr, tallR.x + (tallR.w - tExt.width) * 0.5f, tallR.y + tallR.h * 0.5f + tExt.height * 0.4f);
        cairo_show_text(cr, tallLabel);
        cairo_new_path(cr);
    }

    // 3. [ ⚙ CONFIG ] Button
    const Rect cfgR = { 720.0f, 12.0f, 96.0f, 22.0f };
    if (photoReal) {
        if (isConfigOpen) {
            cairo_set_source_rgba(cr, 0.28, 0.20, 0.08, 0.98);
            cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.5);
            setColor(cr, Palette::TextGold);
            cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
            cairo_stroke(cr);

            // Active amber LED indicator
            cairo_new_sub_path(cr);
            cairo_arc(cr, cfgR.x + 10.0f, cfgR.y + cfgR.h * 0.5f, 3.2, 0, 2 * M_PI);
            setColor(cr, Palette::LedAmber);
            cairo_fill(cr);
        } else {
            cairo_set_source_rgba(cr, 0.09, 0.10, 0.13, 0.95);
            cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.85, 0.70, 0.35, 0.85);
            cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
            cairo_stroke(cr);

            // Dim LED
            cairo_new_sub_path(cr);
            cairo_arc(cr, cfgR.x + 10.0f, cfgR.y + cfgR.h * 0.5f, 2.8, 0, 2 * M_PI);
            cairo_set_source_rgba(cr, 0.4, 0.3, 0.1, 0.6);
            cairo_fill(cr);
        }
        cairo_set_font_size(cr, 9.0);
        setColor(cr, isConfigOpen ? Palette::TextWhite : Palette::TextGold);
    } else {
        cairo_set_source_rgba(cr, isConfigOpen ? 0.85 : 0.95, isConfigOpen ? 0.85 : 0.95, isConfigOpen ? 0.85 : 0.95, 1.0);
        cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_rectangle(cr, cfgR.x, cfgR.y, cfgR.w, cfgR.h);
        cairo_stroke(cr);
        cairo_set_font_size(cr, 9.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
    }
    const char* cfgText = isConfigOpen ? "⚙ CONFIG ▲" : "⚙ CONFIG ▼";
    cairo_move_to(cr, cfgR.x + 18.0f, cfgR.y + cfgR.h * 0.5f + 3.2f);
    cairo_show_text(cr, cfgText);
        cairo_new_path(cr);

    // =========================================================================
    // 4. MAIN METER DISPLAY
    // =========================================================================
    if (podChannelMode == 0) {
        // -------------------------------------------------------------
        // MODE 0: STEREO (2-CHANNEL)
        // -------------------------------------------------------------
        const float barX = 110.0f;
        const float barW = 560.0f;
        const float barH = 22.0f;
        const float barY1 = 46.0f;
        const float barY2 = 80.0f;

        // Channel Badges
        auto drawChBadge = [&](float bx, float by, const char* name, Color col) {
            cairo_set_source_rgba(cr, col.r * 0.15, col.g * 0.15, col.b * 0.15, 0.95);
            cairo_rectangle(cr, bx, by, 28.0f, barH);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.2);
            setColor(cr, col);
            cairo_rectangle(cr, bx, by, 28.0f, barH);
            cairo_stroke(cr);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 11.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, name, &ext);
            cairo_move_to(cr, bx + (28.0f - ext.width) * 0.5f, by + barH * 0.5f + ext.height * 0.4f);
            cairo_show_text(cr, name);
        cairo_new_path(cr);
        };

        drawChBadge(75.0f, barY1, "L", Palette::LedGreen);
        drawChBadge(75.0f, barY2, "R", Palette::LedGreen);

        // Convert dB levels to segments
        auto dbToSeg = [](float db) -> int {
            if (db <= -54.0f) return 0;
            if (db >= 4.0f) return 57;
            const float norm = (db + 54.0f) / 58.0f;
            return std::clamp(static_cast<int>(std::round(norm * 57.0f)), 0, 57);
        };

        const int segL = dbToSeg(vuLevels[0]);
        const int segR = dbToSeg(vuLevels[1]);
        const int ppmL = dbToSeg(ppmLevels[0]);
        const int ppmR = dbToSeg(ppmLevels[1]);
        const int pkL = dbToSeg(peakHoldLevels[0]);
        const int pkR = dbToSeg(peakHoldLevels[1]);

        drawMeter57(cr, barX, barY1, barW, barH, segL, ppmL, pkL, stickyOverloads[0], theme, true);
        drawMeter57(cr, barX, barY2, barW, barH, segR, ppmR, pkR, stickyOverloads[1], theme, false);

        // Digital Numeric Readout Boxes (Digits!)
        auto drawDigitsBox = [&](float dx, float dy, const char* ch, float valDb, float pkDb) {
            cairo_set_source_rgba(cr, 0.03, 0.04, 0.05, 0.98);
            cairo_rectangle(cr, dx, dy, 130.0f, barH);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            if (photoReal) {
                cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.9);
            } else {
                cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
            }
            cairo_rectangle(cr, dx, dy, 130.0f, barH);
            cairo_stroke(cr);

            char buf[32];
            std::snprintf(buf, sizeof(buf), "%s:%+5.1f dB", ch, valDb);
            cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            setColor(cr, valDb >= -0.5f ? Palette::LedRed : (valDb >= -3.0f ? Palette::LedAmber : Palette::LedGreen));
            cairo_move_to(cr, dx + 6.0f, dy + 15.0f);
            cairo_show_text(cr, buf);
        cairo_new_path(cr);

            char pkBuf[16];
            std::snprintf(pkBuf, sizeof(pkBuf), "PK:%+.0f", pkDb);
            cairo_set_font_size(cr, 7.5);
            setColor(cr, Palette::TextGold);
            cairo_move_to(cr, dx + 88.0f, dy + 14.5f);
            cairo_show_text(cr, pkBuf);
        cairo_new_path(cr);
        };

        drawDigitsBox(680.0f, barY1, "L", vuLevels[0], peakHoldLevels[0]);
        drawDigitsBox(680.0f, barY2, "R", vuLevels[1], peakHoldLevels[1]);

        // Phase Correlation Bar
        const int corrSeg = std::clamp(static_cast<int>(std::round(correlation * 3.0f)), -3, 3);
        drawCorrelationBar(cr, 280.0f, 118.0f, 240.0f, 18.0f, corrSeg, theme);

        // Digital Correlation Readout Box
        cairo_set_source_rgba(cr, 0.04, 0.05, 0.06, 0.98);
        cairo_rectangle(cr, 530.0f, 118.0f, 120.0f, 18.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.9);
        cairo_rectangle(cr, 530.0f, 118.0f, 120.0f, 18.0f);
        cairo_stroke(cr);

        char corrBuf[32];
        std::snprintf(corrBuf, sizeof(corrBuf), "r = %+4.2f [%s]", correlation, correlation >= 0.0f ? "IN" : "OUT");
        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        setColor(cr, correlation >= 0.0f ? Palette::LedGreen : Palette::LedRed);
        cairo_move_to(cr, 536.0f, 131.0f);
        cairo_show_text(cr, corrBuf);
        cairo_new_path(cr);

        // Annunciator LEDs
        auto drawAnnunciator = [&](float ax, float ay, const char* txt, bool active, Color col) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, ax, ay, 3.2, 0, 2 * M_PI);
            if (active) {
                setColor(cr, col);
            } else {
                cairo_set_source_rgba(cr, col.r * 0.15, col.g * 0.15, col.b * 0.15, 0.4);
            }
            cairo_fill(cr);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.0);
            setColor(cr, active ? Palette::TextWhite : Palette::TextDim);
            cairo_move_to(cr, ax + 6.0f, ay + 2.8f);
            cairo_show_text(cr, txt);
        cairo_new_path(cr);
        };

        drawAnnunciator(75.0f, 126.0f, "AES LOCK", true, Palette::LedGreen);
        drawAnnunciator(145.0f, 126.0f, "48 kHz", true, Palette::TextGold);
        drawAnnunciator(205.0f, 126.0f, "CLIP L", stickyOverloads[0], Palette::LedRed);
        drawAnnunciator(245.0f, 126.0f, "CLIP R", stickyOverloads[1], Palette::LedRed);

    } else if (podChannelMode == 1) {
        // -------------------------------------------------------------
        // MODE 1: 5.1 SURROUND (6-CHANNEL) - 2RU (280.0f)
        // -------------------------------------------------------------
        const char* const chNames[6] = { "L", "R", "C", "LFE", "Ls", "Rs" };
        const Color chColors[6] = {
            Palette::LedGreen, Palette::LedGreen, Palette::TextGold,
            Palette::LedAmber, Palette::ElmaBlue, Palette::ElmaBlue
        };

        const float baseCy = 44.0f;
        const float barH = 22.0f;
        const float barGap = 7.0f;

        for (int ch = 0; ch < 6; ++ch) {
            const float cy = baseCy + ch * (barH + barGap);

            // Channel Badge
            cairo_set_source_rgba(cr, chColors[ch].r * 0.15, chColors[ch].g * 0.15, chColors[ch].b * 0.15, 0.95);
            cairo_rectangle(cr, 75.0f, cy, 32.0f, barH);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            setColor(cr, chColors[ch]);
            cairo_rectangle(cr, 75.0f, cy, 32.0f, barH);
            cairo_stroke(cr);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, chNames[ch], &ext);
            cairo_move_to(cr, 75.0f + (32.0f - ext.width) * 0.5f, cy + barH * 0.5f + ext.height * 0.4f);
            cairo_show_text(cr, chNames[ch]);
        cairo_new_path(cr);

            // Bargraph (Only Channel 0 draws precision scale markings at top)
            const float db = vuLevels[ch];
            const float norm = std::clamp((db + 54.0f) / 58.0f, 0.0f, 1.0f);
            const int seg = static_cast<int>(std::round(norm * 57.0f));
            drawMeter57(cr, 114.0f, cy, 556.0f, barH, seg, seg + 2, seg + 4, stickyOverloads[ch], theme, (ch == 0));

            // Digital Readout Digits Box
            cairo_set_source_rgba(cr, 0.03, 0.04, 0.05, 0.98);
            cairo_rectangle(cr, 680.0f, cy, 130.0f, barH);
            cairo_fill(cr);
            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.8);
            cairo_rectangle(cr, 680.0f, cy, 130.0f, barH);
            cairo_stroke(cr);

            char buf[32];
            std::snprintf(buf, sizeof(buf), "%-3s:%+5.1f dB", chNames[ch], db);
            cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            setColor(cr, db >= -0.5f ? Palette::LedRed : (db >= -3.0f ? Palette::LedAmber : Palette::LedGreen));
            cairo_move_to(cr, 685.0f, cy + barH * 0.5f + 3.2f);
            cairo_show_text(cr, buf);
        cairo_new_path(cr);
        }

        // Surround Correlation Indicator
        const int corrSeg = std::clamp(static_cast<int>(std::round(correlation * 3.0f)), -3, 3);
        const float corrY = baseCy + 6 * (barH + barGap) + 6.0f;
        drawCorrelationBar(cr, 220.0f, corrY, 160.0f, 16.0f, corrSeg, theme);

        // Digital Correlation Readout Box
        cairo_set_source_rgba(cr, 0.04, 0.05, 0.06, 0.98);
        cairo_rectangle(cr, 390.0f, corrY, 130.0f, 16.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.9);
        cairo_rectangle(cr, 390.0f, corrY, 130.0f, 16.0f);
        cairo_stroke(cr);

        char corrBuf[32];
        std::snprintf(corrBuf, sizeof(corrBuf), "r = %+4.2f [%s]", correlation, correlation >= 0.0f ? "IN" : "OUT");
        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        setColor(cr, correlation >= 0.0f ? Palette::LedGreen : Palette::LedRed);
        cairo_move_to(cr, 396.0f, corrY + 11.5f);
        cairo_show_text(cr, corrBuf);
        cairo_new_path(cr);

    } else if (podChannelMode == 2) {
        // -------------------------------------------------------------
        // MODE 2: 32 INPUTS (32 CHANNELS MATRIX)
        // Can fit in 1RU (180px) or expand to 3RU (420px) when taller
        // -------------------------------------------------------------
        const bool isTall = (h > 200.0f);
        const float topY = isTall ? 50.0f : 44.0f;
        const float botY = isTall ? 360.0f : 124.0f;
        const float colH = botY - topY;
        const int kColSegs = isTall ? 32 : 18;
        const float segH = (colH - (kColSegs - 1) * 1.0f) / kColSegs;
        const float startX = 110.0f;
        const float pitch = 20.0f;
        const float colW = 14.0f;

        // Vertical Scale Numbers on Left
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, isTall ? 7.5 : 6.8);
        setColor(cr, Palette::TextDim);

        if (isTall) {
            const char* vMarks[] = { "+4", "+2", "0", "-3", "-6", "-10", "-14", "-18", "-24", "-30", "-36", "-42", "-48", "-54" };
            const float vNorms[] = { 1.0f, 0.965f, 0.931f, 0.879f, 0.827f, 0.758f, 0.689f, 0.620f, 0.517f, 0.413f, 0.310f, 0.206f, 0.103f, 0.0f };
            for (size_t vm = 0; vm < sizeof(vMarks) / sizeof(vMarks[0]); ++vm) {
                const float vy = botY - vNorms[vm] * colH;
                cairo_move_to(cr, 74.0f, vy + 2.5f);
                cairo_show_text(cr, vMarks[vm]);
                cairo_new_path(cr);
                // Tick mark
                cairo_set_line_width(cr, 0.8);
                cairo_set_source_rgba(cr, 0.4, 0.45, 0.5, 0.5);
                cairo_move_to(cr, 94.0f, vy);
                cairo_line_to(cr, 99.0f, vy);
                cairo_stroke(cr);
            }
        } else {
            // 1RU Compact Vertical Scale
            const char* vMarks[] = { "+4", "0", "-6", "-12", "-24", "-40" };
            const float vNorms[] = { 1.0f, 0.86f, 0.72f, 0.55f, 0.32f, 0.0f };
            for (size_t vm = 0; vm < 6; ++vm) {
                const float vy = botY - vNorms[vm] * colH;
                cairo_move_to(cr, 78.0f, vy + 2.5f);
                cairo_show_text(cr, vMarks[vm]);
                cairo_new_path(cr);
                cairo_set_line_width(cr, 0.8);
                cairo_set_source_rgba(cr, 0.4, 0.45, 0.5, 0.5);
                cairo_move_to(cr, 97.0f, vy);
                cairo_line_to(cr, 104.0f, vy);
                cairo_stroke(cr);
            }
        }

        for (int ch = 0; ch < 32; ++ch) {
            const float cx = startX + ch * pitch;

            // Bank divider lines every 8 channels
            if (ch > 0 && ch % 8 == 0) {
                cairo_set_line_width(cr, 1.2);
                setColor(cr, Palette::TextGold);
                cairo_move_to(cr, cx - pitch * 0.5f, topY - 4.0f);
                cairo_line_to(cr, cx - pitch * 0.5f, botY + (isTall ? 16.0f : 12.0f));
                cairo_stroke(cr);
            }

            // Calculate active segments
            const float db = vuLevels[ch];
            const float norm = std::clamp((db + 54.0f) / 58.0f, 0.0f, 1.0f);
            const int activeSegs = static_cast<int>(std::round(norm * kColSegs));

            // Background
            cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 0.98);
            cairo_rectangle(cr, cx, topY, colW, colH);
            cairo_fill(cr);

            // Segments from bottom up
            const int greenSegs = isTall ? 20 : 11;
            const int amberSegs = isTall ? 28 : 15;
            for (int s = 0; s < kColSegs; ++s) {
                const float sy = botY - (s + 1) * (segH + 1.0f);
                Color sc = (s < greenSegs) ? Palette::LedGreen : (s < amberSegs ? Palette::LedAmber : Palette::LedRed);
                if (s < activeSegs) {
                    setColor(cr, sc);
                } else {
                    cairo_set_source_rgba(cr, sc.r * 0.12, sc.g * 0.12, sc.b * 0.12, 0.4);
                }
                cairo_rectangle(cr, cx + 1.0f, sy, colW - 2.0f, segH);
                cairo_fill(cr);
            }

            // Channel label below
            char chLbl[8];
            std::snprintf(chLbl, sizeof(chLbl), "%02d", ch + 1);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, isTall ? 7.5 : 6.5);
            setColor(cr, ch % 2 == 0 ? Palette::TextWhite : Palette::TextDim);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, chLbl, &ext);
            cairo_move_to(cr, cx + (colW - ext.width) * 0.5f, botY + (isTall ? 12.0f : 9.5f));
            cairo_show_text(cr, chLbl);
            cairo_new_path(cr);
        }

        // Bottom Telemetry Readout Display
        cairo_set_source_rgba(cr, 0.04, 0.05, 0.06, 0.95);
        cairo_rectangle(cr, 105.0f, h - 34.0f, 410.0f, 22.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.8);
        cairo_rectangle(cr, 105.0f, h - 34.0f, 410.0f, 22.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, 115.0f, h - 19.5f);
        cairo_show_text(cr, isTall
            ? "32-CH MATRIX BRIDGE • BANK 1-4 • 0VU = +4dBu • PEAK: CH 04 (-1.2 dBFS)"
            : "32-CH MATRIX 1RU COMPACT • BANK 1-4 • 0VU = +4dBu • PEAK: CH 04 (-1.2 dBFS)");
        cairo_new_path(cr);

    } else if (podChannelMode == 3) {
        // -------------------------------------------------------------
        // MODE 3: 64 INPUTS (64 CHANNELS DUAL-DECK) - 4RU (580.0f)
        // -------------------------------------------------------------
        const float startX = 105.0f;
        const float pitch = 20.0f;
        const float colW = 14.0f;
        constexpr int kSegs = 24;

        auto drawDeck = [&](int chStart, float deckTop, float deckBot, bool isUpper) {
            const float deckH = deckBot - deckTop;
            const float sH = (deckH - (kSegs - 1) * 1.0f) / kSegs;

            // Vertical Scale Numbers on Left
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 7.0);
            setColor(cr, Palette::TextDim);
            const char* vMarks[] = { "+4", "0", "-6", "-12", "-18", "-24", "-36", "-48" };
            const float vNorms[] = { 1.0f, 0.90f, 0.78f, 0.65f, 0.50f, 0.36f, 0.18f, 0.0f };
            for (size_t vm = 0; vm < 8; ++vm) {
                const float vy = deckBot - vNorms[vm] * deckH;
                cairo_move_to(cr, 74.0f, vy + 2.5f);
                cairo_show_text(cr, vMarks[vm]);
        cairo_new_path(cr);
                // Tick mark
                cairo_set_line_width(cr, 0.8);
                cairo_set_source_rgba(cr, 0.4, 0.45, 0.5, 0.4);
                cairo_move_to(cr, 94.0f, vy);
                cairo_line_to(cr, 99.0f, vy);
                cairo_stroke(cr);
            }

            for (int i = 0; i < 32; ++i) {
                const int ch = chStart + i;
                const float cx = startX + i * pitch;

                // Bank divider lines every 8 channels
                if (i > 0 && i % 8 == 0) {
                    cairo_set_line_width(cr, 1.2);
                    setColor(cr, Palette::TextGold);
                    cairo_move_to(cr, cx - pitch * 0.5f, deckTop - 4.0f);
                    cairo_line_to(cr, cx - pitch * 0.5f, deckBot + 4.0f);
                    cairo_stroke(cr);
                }

                const float db = vuLevels[ch];
                const float norm = std::clamp((db + 54.0f) / 58.0f, 0.0f, 1.0f);
                const int activeSegs = static_cast<int>(std::round(norm * kSegs));

                // Background
                cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 0.98);
                cairo_rectangle(cr, cx, deckTop, colW, deckH);
                cairo_fill(cr);

                for (int s = 0; s < kSegs; ++s) {
                    const float sy = deckBot - (s + 1) * (sH + 1.0f);
                    Color sc = (s < 14) ? Palette::LedGreen : (s < 20 ? Palette::LedAmber : Palette::LedRed);
                    if (s < activeSegs) {
                        setColor(cr, sc);
                    } else {
                        cairo_set_source_rgba(cr, sc.r * 0.12, sc.g * 0.12, sc.b * 0.12, 0.4);
                    }
                    cairo_rectangle(cr, cx + 1.0f, sy, colW - 2.0f, sH);
                    cairo_fill(cr);
                }

                // Channel number
                char buf[8];
                std::snprintf(buf, sizeof(buf), "%02d", ch + 1);
                cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
                cairo_set_font_size(cr, 6.5);
                setColor(cr, ch % 2 == 0 ? Palette::TextWhite : Palette::TextDim);
                cairo_text_extents_t ext;
                cairo_text_extents(cr, buf, &ext);
                const float lblY = isUpper ? (deckTop - 3.5f) : (deckBot + 10.0f);
                cairo_move_to(cr, cx + (colW - ext.width) * 0.5f, lblY);
                cairo_show_text(cr, buf);
        cairo_new_path(cr);
            }
        };

        drawDeck(0, 60.0f, 270.0f, true);

        // Mid-Deck Division Bar
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.10, 0.95);
        cairo_rectangle(cr, 70.0f, 286.0f, 750.0f, 18.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.35, 0.38, 0.42, 0.7);
        cairo_rectangle(cr, 70.0f, 286.0f, 750.0f, 18.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.0);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, 85.0f, 298.5f);
        cairo_show_text(cr, "── UPPER DECK: CH 01-32 [MADI/AES STREAM A] ────── LOWER DECK: CH 33-64 [MADI/AES STREAM B] ──");
        cairo_new_path(cr);

        drawDeck(32, 320.0f, 530.0f, false);

        // Bottom Telemetry Readout Display
        cairo_set_source_rgba(cr, 0.04, 0.05, 0.06, 0.95);
        cairo_rectangle(cr, 105.0f, h - 34.0f, 410.0f, 22.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 0.8);
        cairo_rectangle(cr, 105.0f, h - 34.0f, 410.0f, 22.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.0);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, 115.0f, h - 19.5f);
        cairo_show_text(cr, "64-CH BROADCAST MATRIX • UPPER: 1-32 / LOWER: 33-64 • PEAK: -0.8 dBFS");
        cairo_new_path(cr);
    }

    // 5. Bottom Controls on Faceplate (Rendered before config overlay)
    drawThemeToggle(cr, model.themeToggleRect, theme);
    drawWebRemoteBadge(cr, model.webRemoteRect, theme, model.modelCode);

    // =========================================================================
    // 6. CONFIG DRAWER OVERLAY (when isConfigOpen == true)
    // =========================================================================
    if (isConfigOpen) {
        const float dx = 405.0f;
        const float dy = 6.0f;
        const float dw = 435.0f;
        const float dh = 168.0f;

        // Drawer drop shadow
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.75);
        cairo_rectangle(cr, dx - 6.0f, dy + 2.0f, dw + 12.0f, dh + 6.0f);
        cairo_fill(cr);

        // Solid brushed chassis drawer body
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_rectangle(cr, dx, dy, dw, dh);
        cairo_fill(cr);

        // Gold border
        cairo_set_line_width(cr, 1.5);
        setColor(cr, Palette::TextGold);
        cairo_rectangle(cr, dx, dy, dw, dh);
        cairo_stroke(cr);

        // Header Title
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 10.5);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, dx + 14.0f, dy + 20.0f);
        cairo_show_text(cr, "POD22 HARDWARE & DSP CONFIGURATION");
        cairo_new_path(cr);

        // Close Button [ ✕ CLOSE ]
        const float clX = 780.0f;
        const float clY = 14.0f;
        const float clW = 48.0f;
        const float clH = 20.0f;
        cairo_set_source_rgba(cr, 0.22, 0.08, 0.08, 0.95);
        cairo_rectangle(cr, clX, clY, clW, clH);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.2);
        setColor(cr, Palette::LedRed);
        cairo_rectangle(cr, clX, clY, clW, clH);
        cairo_stroke(cr);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        setColor(cr, Palette::TextWhite);
        cairo_move_to(cr, clX + 6.0f, clY + 14.0f);
        cairo_show_text(cr, "✕ CLOSE");
        cairo_new_path(cr);

        // Divider
        cairo_set_line_width(cr, 0.8);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, dx + 10.0f, dy + 30.0f);
        cairo_line_to(cr, dx + dw - 10.0f, dy + 30.0f);
        cairo_stroke(cr);

        // Draw Knobs (CAL TRIM & DELAY) inside config
        for (const auto& knob : model.knobs) {
            drawKnob(cr, knob, false, false, theme);
        }

        // Draw Buttons (PHASE L, PHASE R, MUTE) inside config
        for (const auto& btn : model.buttons) {
            drawButton(cr, btn, false, theme);
        }

        // Right side: DSP Option Selectors
        const float optX = dx + 265.0f;
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        setColor(cr, Palette::TextGold);

        cairo_move_to(cr, optX, dy + 45.0f);
        cairo_show_text(cr, "CAL REF:  +4 dBu (0VU)");
        cairo_move_to(cr, optX, dy + 65.0f);
        cairo_show_text(cr, "DIG REF:  -20 dBFS");
        cairo_new_path(cr);
        cairo_move_to(cr, optX, dy + 85.0f);
        cairo_show_text(cr, "BALLISTICS: VU / PPM 1");
        cairo_new_path(cr);

        // Reset Peaks button
        cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 0.95);
        cairo_rectangle(cr, optX, dy + 98.0f, 120.0f, 20.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        setColor(cr, Palette::TextGold);
        cairo_rectangle(cr, optX, dy + 98.0f, 120.0f, 20.0f);
        cairo_stroke(cr);
        cairo_set_font_size(cr, 8.0);
        setColor(cr, Palette::TextWhite);
        cairo_move_to(cr, optX + 14.0f, dy + 111.0f);
        cairo_show_text(cr, "↺ RESET PEAKS");
        cairo_new_path(cr);

        // Hardware lock status
        cairo_set_font_size(cr, 7.5);
        setColor(cr, Palette::TextDim);
        cairo_move_to(cr, optX, dy + 138.0f);
        cairo_show_text(cr, "AES/EBU LOCKED • 48 kHz");
        cairo_new_path(cr);
    }
}

void SharedGraphicsCore::drawAnalogMeter(
    cairo_t* cr,
    float x,
    float y,
    float w,
    float h,
    float needleNorm,
    engine::MeterMovementStyle style,
    AestheticTheme theme)
{
    const float cx = x + w / 2.0f;
    const float cy = y + h * 0.85f;
    const float meterR = h * 0.75f;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_pattern_t* facePat = cairo_pattern_create_radial(cx, y + h * 0.4, 10.0, cx, y + h * 0.4, w * 0.6);
        if (style == engine::MeterMovementStyle::TraditionalSimpson) {
            cairo_pattern_add_color_stop_rgba(facePat, 0.0, 1.00, 0.94, 0.80, 1.0);
            cairo_pattern_add_color_stop_rgba(facePat, 0.7, 0.95, 0.88, 0.70, 1.0);
            cairo_pattern_add_color_stop_rgba(facePat, 1.0, 0.85, 0.76, 0.58, 1.0);
        } else {
            cairo_pattern_add_color_stop_rgba(facePat, 0.0, 0.98, 0.98, 1.00, 1.0);
            cairo_pattern_add_color_stop_rgba(facePat, 1.0, 0.88, 0.90, 0.92, 1.0);
        }
        cairo_set_source(cr, facePat);
        cairo_rectangle(cr, x + 3, y + 3, w - 6, h - 6);
        cairo_fill(cr);
        cairo_pattern_destroy(facePat);

        const double aStart = -0.65 * M_PI;
        const double aZero  = -0.42 * M_PI;
        const double aEnd   = -0.35 * M_PI;

        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
        cairo_arc(cr, cx, cy, meterR, aStart, aZero);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
        cairo_arc(cr, cx, cy, meterR, aZero, aEnd);
        cairo_stroke(cr);

        const double needleAngle = aStart + std::clamp(static_cast<double>(needleNorm), 0.0, 1.0) * (aEnd - aStart);

        // Needle Shadow
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.3);
        cairo_move_to(cr, cx + 3, cy + 2);
        cairo_line_to(cr, cx + 3 + (meterR - 2) * std::cos(needleAngle), cy + 2 + (meterR - 2) * std::sin(needleAngle));
        cairo_stroke(cr);

        // Pointer Needle
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_move_to(cr, cx, cy);
        cairo_line_to(cr, cx + (meterR - 2) * std::cos(needleAngle), cy + (meterR - 2) * std::sin(needleAngle));
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, 7.0f, 0, 2 * M_PI);
        cairo_fill(cr);
    } else {
        // CAD Manual Style
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        const double aStart = -0.65 * M_PI;
        const double aEnd   = -0.35 * M_PI;
        cairo_arc(cr, cx, cy, meterR, aStart, aEnd);
        cairo_stroke(cr);

        const double needleAngle = aStart + std::clamp(static_cast<double>(needleNorm), 0.0, 1.0) * (aEnd - aStart);
        cairo_set_line_width(cr, 1.8);
        cairo_set_source_rgba(cr, 0.8, 0.1, 0.1, 1.0);
        cairo_move_to(cr, cx, cy);
        cairo_line_to(cr, cx + meterR * std::cos(needleAngle), cy + meterR * std::sin(needleAngle));
        cairo_stroke(cr);
    }
}

void SharedGraphicsCore::drawVerticalEdgewiseMeter(
    cairo_t* cr,
    float x,
    float y,
    float w,
    float h,
    float needlePosition,
    const char* label,
    AestheticTheme theme)
{
    if (theme == AestheticTheme::PhotoRealisticHardware) {
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_pattern_t* slotPat = cairo_pattern_create_linear(x, y, x + w, y);
        cairo_pattern_add_color_stop_rgba(slotPat, 0.0, 0.95, 0.85, 0.60, 1.0);
        cairo_pattern_add_color_stop_rgba(slotPat, 1.0, 0.85, 0.72, 0.45, 1.0);
        cairo_set_source(cr, slotPat);
        cairo_rectangle(cr, x + 2, y + 2, w - 4, h - 4);
        cairo_fill(cr);
        cairo_pattern_destroy(slotPat);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 0.85);
        for (int i = 0; i <= 10; ++i) {
            const float my = y + 4.0f + (i / 10.0f) * (h - 8.0f);
            cairo_move_to(cr, x + 2, my);
            cairo_line_to(cr, x + 7, my);
            cairo_stroke(cr);
        }

        const float ny = y + 4.0f + (1.0f - std::clamp(needlePosition, 0.0f, 1.0f)) * (h - 8.0f);
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_move_to(cr, x + 2, ny);
        cairo_line_to(cr, x + w - 2, ny);
        cairo_stroke(cr);

        if (label) {
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            setColor(cr, Palette::TextGold);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, label, &ext);
            cairo_move_to(cr, x + (w - ext.width) * 0.5f, y + h + 11.0f);
            cairo_show_text(cr, label);
        cairo_new_path(cr);
        }
    } else {
        // CAD Manual Vertical Meter
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        for (int i = 0; i <= 10; ++i) {
            const float my = y + 4.0f + (i / 10.0f) * (h - 8.0f);
            cairo_move_to(cr, x + 1, my);
            cairo_line_to(cr, x + 6, my);
            cairo_stroke(cr);
        }

        const float ny = y + 4.0f + (1.0f - std::clamp(needlePosition, 0.0f, 1.0f)) * (h - 8.0f);
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.82, 0.12, 0.12, 1.0);
        cairo_move_to(cr, x + 2, ny);
        cairo_line_to(cr, x + w - 2, ny);
        cairo_stroke(cr);

        if (label) {
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, label, &ext);
            cairo_move_to(cr, x + (w - ext.width) * 0.5f, y + h + 11.0f);
            cairo_show_text(cr, label);
        cairo_new_path(cr);
        }
    }
}

void SharedGraphicsCore::drawXtm4Panel(
    cairo_t* cr,
    float w,
    float h,
    float vuL,
    float rangeL,
    float vuR,
    float rangeR,
    float correlation,
    const char* displayText,
    AestheticTheme theme)
{
    // =========================================================================
    // WARD-BECK SYSTEMS XTM4 EXTENDED RANGE TEST METER (SELECT SERIES)
    // 4-METER 2RU FRONT PANEL (MATCHING UPLOADED REFERENCE PHOTO & OPEN-AIR)
    // =========================================================================
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Chassis Background (Dark Charcoal / Black Anodized)
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.09, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        // Rack ears (Left: 0 to 45, Right: w-45 to w)
        drawRackEarSlot(cr, 12.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, 12.0f, h - 32.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, h - 32.0f, 20.0f, 10.0f, true);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, w - 6, h - 6);
        cairo_stroke(cr);
    }

    // 2. Select Series Green Pinstripe Outer Border
    const float bx = 55.0f;
    const float by = 28.0f;
    const float bw = w - 110.0f;
    const float bh = 158.0f;
    const float br = 8.0f;

    cairo_new_sub_path(cr);
    cairo_arc(cr, bx + bw - br, by + br, br, -M_PI_2, 0);
    cairo_arc(cr, bx + bw - br, by + bh - br, br, 0, M_PI_2);
    cairo_arc(cr, bx + br, by + bh - br, br, M_PI_2, M_PI);
    cairo_arc(cr, bx + br, by + br, br, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    cairo_set_line_width(cr, 2.0);
    if (photoReal) {
        setColor(cr, Palette::WbsGreen);
    } else {
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    }
    cairo_stroke(cr);

    // 3. Header Silkscreen
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.0);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_move_to(cr, 68.0f, 20.0f);
    cairo_show_text(cr, "WARD-BECK SYSTEMS");
        cairo_new_path(cr);

    cairo_move_to(cr, w - 315.0f, 20.0f);
    cairo_show_text(cr, "XTM4 EXTENDED RANGE TEST METER");
        cairo_new_path(cr);

    // 4. Center Top Phase Correlation Bar (0° to 180°, 9 LEDs)
    const float phaseCenterX = w * 0.5f;
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, phaseCenterX - 56.0f, 18.0f);
    cairo_show_text(cr, "0°");
        cairo_new_path(cr);
    cairo_move_to(cr, phaseCenterX + 44.0f, 18.0f);
    cairo_show_text(cr, "180°");
        cairo_new_path(cr);

    const int activePhaseLed = std::clamp(static_cast<int>(std::round((correlation + 1.0f) * 4.0f)), 0, 8);
    for (int i = 0; i < 9; ++i) {
        const float lx = phaseCenterX - 36.0f + i * 9.0f;
        const float ly = 15.0f;
        const bool isLit = (i == activePhaseLed);

        if (photoReal) {
            if (isLit) {
                // Lit bright yellow-green with soft bloom
                cairo_pattern_t* ledGlow = cairo_pattern_create_radial(lx, ly, 0.5, lx, ly, 6.0);
                cairo_pattern_add_color_stop_rgba(ledGlow, 0.0, 0.85, 1.0, 0.20, 1.0);
                cairo_pattern_add_color_stop_rgba(ledGlow, 1.0, 0.0, 0.9, 0.46, 0.0);
                cairo_set_source(cr, ledGlow);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 6.0, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(ledGlow);

                cairo_set_source_rgba(cr, 0.90, 1.0, 0.30, 1.0);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
                cairo_fill(cr);
            } else {
                cairo_set_source_rgba(cr, 0.08, 0.25, 0.12, 0.6);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, isLit ? 0.82 : 0.08, 0.12, 0.12, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
            if (isLit) cairo_fill(cr);
            else cairo_stroke(cr);
        }
    }

    // 5. Center Control Console Section
    const float cw = 126.0f;
    const float ch = 158.0f;
    const float cx = (w - cw) * 0.5f;
    const float cy = 28.0f;

    // Green control housing
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.00, 0.82, 0.40, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.04, 0.45, 0.20, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_stroke(cr);
    }

    // Alphanumeric Vacuum-Fluorescent Display (Top of Center Console)
    const float dw = 98.0f;
    const float dh = 30.0f;
    const float dx = cx + (cw - dw) * 0.5f;
    const float dy = cy + 10.0f;

    cairo_set_source_rgba(cr, 0.03, 0.05, 0.04, 1.0);
    cairo_rectangle(cr, dx, dy, dw, dh);
    cairo_fill(cr);

    cairo_set_line_width(cr, 1.2);
    cairo_set_source_rgba(cr, 0.12, 0.25, 0.18, 1.0);
    cairo_rectangle(cr, dx, dy, dw, dh);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 14.0);
    if (photoReal) cairo_set_source_rgba(cr, 0.35, 1.0, 0.55, 1.0);
    else cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);

    const char* txt = displayText ? displayText : "A1   +4";
    cairo_text_extents_t txtExt;
    cairo_text_extents(cr, txt, &txtExt);
    cairo_move_to(cr, dx + (dw - txtExt.width) * 0.5f, dy + 21.0f);
    cairo_show_text(cr, txt);
        cairo_new_path(cr);

    // 4 Black Pushbuttons (MODE, SOURCE, DOWN, UP)
    const char* btnLabels[] = { "MODE", "SOURCE", "DOWN", "UP" };
    const char* jackLabels[] = { "CHA", "CHB", "AES", "HDST" };

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 7.5);
    for (int i = 0; i < 4; ++i) {
        const float bx = cx + 11.0f + i * 27.0f;
        const float by = cy + 50.0f;

        // Label above button
        if (photoReal) cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, btnLabels[i], &ext);
        cairo_move_to(cr, bx + 11.0f - ext.width * 0.5f, by - 3.0f);
        cairo_show_text(cr, btnLabels[i]);
        cairo_new_path(cr);

        // Button body
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_rectangle(cr, bx, by, 22.0f, 22.0f);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.28, 0.30, 0.34, 1.0);
        cairo_rectangle(cr, bx, by, 22.0f, 22.0f);
        cairo_stroke(cr);
    }

    // 4 1/4" Front-Panel TRS Test Jacks (CHA, CHB, AES, HDST)
    cairo_set_font_size(cr, 8.0);
    for (int i = 0; i < 4; ++i) {
        const float jx = cx + 22.0f + i * 27.0f;
        const float jy = cy + 120.0f;

        // Label above jack
        if (photoReal) cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, jackLabels[i], &ext);
        cairo_move_to(cr, jx - ext.width * 0.5f, jy - 14.0f);
        cairo_show_text(cr, jackLabels[i]);
        cairo_new_path(cr);

        if (photoReal) {
            // Chrome/Nickel Hex Bezel
            cairo_pattern_t* hexPat = cairo_pattern_create_radial(jx - 3, jy - 3, 1, jx, jy, 11);
            cairo_pattern_add_color_stop_rgba(hexPat, 0.0, 0.95, 0.96, 0.98, 1.0);
            cairo_pattern_add_color_stop_rgba(hexPat, 0.7, 0.70, 0.72, 0.75, 1.0);
            cairo_pattern_add_color_stop_rgba(hexPat, 1.0, 0.35, 0.37, 0.40, 1.0);
            cairo_set_source(cr, hexPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jy, 10.5, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(hexPat);

            // Dark jack receptacle hole
            cairo_set_source_rgba(cr, 0.03, 0.03, 0.04, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jy, 4.8, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jy, 10.0, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_arc(cr, jx, jy, 4.5, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    // 6. THE 4 METERS (Channel A: VU & Range, Channel B: VU & Range)
    auto drawVuMovement = [&](float mx, float my, float mw, float mh, float norm) {
        if (photoReal) {
            // Bezel
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_fill(cr);

            // Incandescent golden amber tungsten glow (#FFB732 to #FF8000)
            cairo_pattern_t* glow = cairo_pattern_create_radial(mx + mw * 0.5f, my + mh * 0.25f, 5.0, mx + mw * 0.5f, my + mh * 0.25f, mw * 0.65f);
            cairo_pattern_add_color_stop_rgba(glow, 0.0, 1.0, 0.88, 0.48, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 0.65, 0.98, 0.70, 0.18, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.85, 0.52, 0.08, 1.0);
            cairo_set_source(cr, glow);
            cairo_rectangle(cr, mx + 2, my + 2, mw - 4, mh - 4);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aZero  = -0.44 * M_PI;
            const double aEnd   = -0.36 * M_PI;

            // Black scale arc (-20 to 0)
            cairo_set_line_width(cr, 1.8);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aStart, aZero);
            cairo_stroke(cr);

            // Red scale arc (0 to +3)
            cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aZero, aEnd);
            cairo_stroke(cr);

            // Ticks
            const double vuTicks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
            cairo_set_line_width(cr, 1.0);
            for (double vt : vuTicks) {
                const double tNorm = (vt <= 0) ? ((vt + 20.0) / 20.0 * 0.75) : (0.75 + (vt / 3.0) * 0.25);
                const double ta = aStart + tNorm * (aEnd - aStart);
                cairo_set_source_rgba(cr, (vt > 0) ? 0.85 : 0.1, (vt > 0) ? 0.12 : 0.1, (vt > 0) ? 0.12 : 0.12, 1.0);
                cairo_move_to(cr, pcx + (pr - 6.0f) * std::cos(ta), pcy + (pr - 6.0f) * std::sin(ta));
                cairo_line_to(cr, pcx + pr * std::cos(ta), pcy + pr * std::sin(ta));
                cairo_stroke(cr);
            }

            // "VU" text
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 7.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_move_to(cr, pcx - 6.0f, my + 14.0f);
            cairo_show_text(cr, "VU");
        cairo_new_path(cr);

            // [WBS] Logo Box
            cairo_set_line_width(cr, 0.8);
            cairo_rectangle(cr, pcx - 11.0f, pcy - pr * 0.52f, 22.0f, 9.0f);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 5.5);
            cairo_move_to(cr, pcx - 8.0f, pcy - pr * 0.52f + 7.0f);
            cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

            // Moving needle
            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.3);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + (pr - 2.0f) * std::cos(needleAngle), pcy + (pr - 2.0f) * std::sin(needleAngle));
            cairo_stroke(cr);
        } else {
            // CAD Mode
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aEnd   = -0.36 * M_PI;
            cairo_arc(cr, pcx, pcy, pr, aStart, aEnd);
            cairo_stroke(cr);

            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.82, 0.12, 0.12, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + pr * std::cos(needleAngle), pcy + pr * std::sin(needleAngle));
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 7.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_move_to(cr, pcx - 6.0f, my + 14.0f);
            cairo_show_text(cr, "VU");
        cairo_new_path(cr);
        }
    };

    auto drawRangeMovement = [&](float mx, float my, float mw, float mh, float norm) {
        if (photoReal) {
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_fill(cr);

            // Darker illuminated dial face (#402808 to #1D1204)
            cairo_pattern_t* glow = cairo_pattern_create_radial(mx + mw * 0.5f, my + mh * 0.25f, 5.0, mx + mw * 0.5f, my + mh * 0.25f, mw * 0.65f);
            cairo_pattern_add_color_stop_rgba(glow, 0.0, 0.45, 0.30, 0.10, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.18, 0.10, 0.04, 1.0);
            cairo_set_source(cr, glow);
            cairo_rectangle(cr, mx + 2, my + 2, mw - 4, mh - 4);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aWedge = -0.42 * M_PI;
            const double aEnd   = -0.36 * M_PI;

            // Arc
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.95, 0.85, 0.70, 0.85);
            cairo_arc(cr, pcx, pcy, pr, aStart, aWedge);
            cairo_stroke(cr);

            // Prominent yellow/amber wedge from +4 to +12
            cairo_set_line_width(cr, 4.0);
            cairo_set_source_rgba(cr, 0.98, 0.75, 0.10, 0.95);
            cairo_arc(cr, pcx, pcy, pr - 1.0f, aWedge, aEnd);
            cairo_stroke(cr);

            // [WBS] Logo
            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 0.95, 0.85, 0.70, 0.7);
            cairo_rectangle(cr, pcx - 11.0f, pcy - pr * 0.52f, 22.0f, 9.0f);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 5.5);
            cairo_move_to(cr, pcx - 8.0f, pcy - pr * 0.52f + 7.0f);
            cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

            // Moving needle
            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.3);
            cairo_set_source_rgba(cr, 0.95, 0.92, 0.88, 0.95);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + (pr - 2.0f) * std::cos(needleAngle), pcy + (pr - 2.0f) * std::sin(needleAngle));
            cairo_stroke(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aEnd   = -0.36 * M_PI;
            cairo_arc(cr, pcx, pcy, pr, aStart, aEnd);
            cairo_stroke(cr);

            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.82, 0.12, 0.12, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + pr * std::cos(needleAngle), pcy + pr * std::sin(needleAngle));
            cairo_stroke(cr);
        }
    };

    // Draw Left Channel A Pair (VU Meter + Extended Range Meter)
    const float meterY = 38.0f;
    const float meterW = 152.0f;
    const float meterH = 92.0f;

    drawVuMovement(72.0f, meterY, meterW, meterH, vuL);
    drawRangeMovement(235.0f, meterY, meterW, meterH, rangeL);

    // Channel A Green Underline & Label
    cairo_set_line_width(cr, 1.5);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_move_to(cr, 72.0f, 142.0f);
    cairo_line_to(cr, 387.0f, 142.0f);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, 205.0f, 154.0f);
    cairo_show_text(cr, "CHANNEL A");
        cairo_new_path(cr);

    // Draw Right Channel B Pair (VU Meter + Extended Range Meter)
    drawVuMovement(w - 387.0f, meterY, meterW, meterH, vuR);
    drawRangeMovement(w - 224.0f, meterY, meterW, meterH, rangeR);

    // Channel B Green Underline & Label
    cairo_move_to(cr, w - 387.0f, 142.0f);
    cairo_line_to(cr, w - 72.0f, 142.0f);
    cairo_stroke(cr);

    cairo_move_to(cr, w - 255.0f, 154.0f);
    cairo_show_text(cr, "CHANNEL B");
        cairo_new_path(cr);

    // 7. Bottom SELECT SERIES Accent Bar
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.00, 0.82, 0.40, 1.0);
        cairo_rectangle(cr, 55.0f, 204.0f, 96.0f, 15.0f);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_move_to(cr, 63.0f, 215.0f);
        cairo_show_text(cr, "SELECT SERIES");
        cairo_new_path(cr);

        cairo_set_line_width(cr, 3.0);
        setColor(cr, Palette::WbsGreen);
        cairo_move_to(cr, 153.0f, 211.5f);
        cairo_line_to(cr, w - 55.0f, 211.5f);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 55.0f, 204.0f, 96.0f, 15.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_move_to(cr, 63.0f, 215.0f);
        cairo_show_text(cr, "SELECT SERIES");
        cairo_new_path(cr);

        cairo_move_to(cr, 153.0f, 211.5f);
        cairo_line_to(cr, w - 55.0f, 211.5f);
        cairo_stroke(cr);
    }
}

void SharedGraphicsCore::drawXtm51Panel(
    cairo_t* cr,
    float w,
    float h,
    float vuL,
    float vuR,
    float vuC,
    float vuLfe,
    float vuLs,
    float vuRs,
    float correlation,
    const char* displayText,
    AestheticTheme theme)
{
    // =========================================================================
    // WARD-BECK SYSTEMS XTM 5.1 PRECISION SURROUND TEST METER (SELECT SERIES)
    // 6-METER 2RU MULTICHANNEL FRONT PANEL (SYMMETRICAL 19" RACKMOUNT)
    // =========================================================================
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Chassis Background (Dark Charcoal / Black Anodized)
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.09, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        // Rack ears (Left: 0 to 45, Right: w-45 to w)
        drawRackEarSlot(cr, 12.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, 12.0f, h - 32.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, h - 32.0f, 20.0f, 10.0f, true);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, w - 6, h - 6);
        cairo_stroke(cr);
    }

    // 2. Select Series Green Pinstripe Outer Border
    const float bx = 52.0f;
    const float by = 24.0f;
    const float bw = w - 104.0f;
    const float bh = h - 48.0f;
    const float br = 8.0f;

    cairo_new_sub_path(cr);
    cairo_arc(cr, bx + bw - br, by + br, br, -M_PI_2, 0);
    cairo_arc(cr, bx + bw - br, by + bh - br, br, 0, M_PI_2);
    cairo_arc(cr, bx + br, by + bh - br, br, M_PI_2, M_PI);
    cairo_arc(cr, bx + br, by + br, br, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    cairo_set_line_width(cr, 2.0);
    if (photoReal) {
        setColor(cr, Palette::WbsGreen);
    } else {
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    }
    cairo_stroke(cr);

    // 3. Header Silkscreen
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 12.0);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_move_to(cr, 66.0f, 18.0f);
    cairo_show_text(cr, "WARD-BECK SYSTEMS");
        cairo_new_path(cr);

    cairo_move_to(cr, w - 345.0f, 18.0f);
    cairo_show_text(cr, "XTM 5.1 PRECISION SURROUND TEST METER");
        cairo_new_path(cr);

    // 4. Center Top Phase Correlation Bar (0° to 180°, 9 LEDs)
    const float phaseCenterX = w * 0.5f;
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, phaseCenterX - 56.0f, 16.0f);
    cairo_show_text(cr, "0°");
        cairo_new_path(cr);
    cairo_move_to(cr, phaseCenterX + 44.0f, 16.0f);
    cairo_show_text(cr, "180°");
        cairo_new_path(cr);

    const int activePhaseLed = std::clamp(static_cast<int>(std::round((correlation + 1.0f) * 4.0f)), 0, 8);
    for (int i = 0; i < 9; ++i) {
        const float lx = phaseCenterX - 36.0f + i * 9.0f;
        const float ly = 13.0f;
        const bool isLit = (i == activePhaseLed);

        if (photoReal) {
            if (isLit) {
                cairo_pattern_t* ledGlow = cairo_pattern_create_radial(lx, ly, 0.5, lx, ly, 6.0);
                cairo_pattern_add_color_stop_rgba(ledGlow, 0.0, 0.85, 1.0, 0.20, 1.0);
                cairo_pattern_add_color_stop_rgba(ledGlow, 1.0, 0.0, 0.9, 0.46, 0.0);
                cairo_set_source(cr, ledGlow);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 6.0, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(ledGlow);

                cairo_set_source_rgba(cr, 0.90, 1.0, 0.30, 1.0);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
                cairo_fill(cr);
            } else {
                cairo_set_source_rgba(cr, 0.08, 0.25, 0.12, 0.6);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, isLit ? 0.82 : 0.08, 0.12, 0.12, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 2.5, 0, 2 * M_PI);
            if (isLit) cairo_fill(cr);
            else cairo_stroke(cr);
        }
    }

    // Lambda to draw an illuminated precision analog needle movement
    auto drawAnalogMeter = [&](float mx, float my, float mw, float mh, float norm, const char* title, bool isLfe) {
        if (photoReal) {
            // Bezel
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_fill(cr);

            // Dial Face Illumination (Tungsten golden amber for VU / Ruby-amber for LFE)
            cairo_pattern_t* glow = cairo_pattern_create_radial(mx + mw * 0.5f, my + mh * 0.25f, 4.0, mx + mw * 0.5f, my + mh * 0.25f, mw * 0.65f);
            if (isLfe) {
                cairo_pattern_add_color_stop_rgba(glow, 0.0, 1.0, 0.80, 0.40, 1.0);
                cairo_pattern_add_color_stop_rgba(glow, 0.65, 0.96, 0.58, 0.15, 1.0);
                cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.80, 0.42, 0.06, 1.0);
            } else {
                cairo_pattern_add_color_stop_rgba(glow, 0.0, 1.0, 0.88, 0.48, 1.0);
                cairo_pattern_add_color_stop_rgba(glow, 0.65, 0.98, 0.70, 0.18, 1.0);
                cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.85, 0.52, 0.08, 1.0);
            }
            cairo_set_source(cr, glow);
            cairo_rectangle(cr, mx + 2, my + 2, mw - 4, mh - 4);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aZero  = -0.44 * M_PI;
            const double aEnd   = -0.36 * M_PI;

            // Black scale arc (-20 to 0)
            cairo_set_line_width(cr, 1.6);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aStart, aZero);
            cairo_stroke(cr);

            // Red scale arc (0 to +3)
            cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aZero, aEnd);
            cairo_stroke(cr);

            // If LFE, draw dedicated amber bass wedge
            if (isLfe) {
                cairo_set_line_width(cr, 3.2);
                cairo_set_source_rgba(cr, 0.95, 0.65, 0.05, 0.85);
                cairo_arc(cr, pcx, pcy, pr - 1.0f, -0.44 * M_PI, aEnd);
                cairo_stroke(cr);
            }

            // Ticks
            const double vuTicks[] = { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 };
            cairo_set_line_width(cr, 0.9);
            for (double vt : vuTicks) {
                const double tNorm = (vt <= 0) ? ((vt + 20.0) / 20.0 * 0.75) : (0.75 + (vt / 3.0) * 0.25);
                const double ta = aStart + tNorm * (aEnd - aStart);
                cairo_set_source_rgba(cr, (vt > 0) ? 0.85 : 0.1, (vt > 0) ? 0.12 : 0.1, (vt > 0) ? 0.12 : 0.12, 1.0);
                cairo_move_to(cr, pcx + (pr - 5.0f) * std::cos(ta), pcy + (pr - 5.0f) * std::sin(ta));
                cairo_line_to(cr, pcx + pr * std::cos(ta), pcy + pr * std::sin(ta));
                cairo_stroke(cr);
            }

            // Title & Channel Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 6.8);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_text_extents_t textExt;
            cairo_text_extents(cr, title, &textExt);
            cairo_move_to(cr, pcx - textExt.width * 0.5f, my + 13.0f);
            cairo_show_text(cr, title);
        cairo_new_path(cr);

            // [WBS] Logo Box
            cairo_set_line_width(cr, 0.7);
            cairo_rectangle(cr, pcx - 9.0f, pcy - pr * 0.52f, 18.0f, 8.0f);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 5.0);
            cairo_move_to(cr, pcx - 7.0f, pcy - pr * 0.52f + 6.0f);
            cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

            // Moving Needle
            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + (pr - 2.0f) * std::cos(needleAngle), pcy + (pr - 2.0f) * std::sin(needleAngle));
            cairo_stroke(cr);
        } else {
            // CAD Mode
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);

            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.18f;
            const float pr = mh * 0.96f;
            const double aStart = -0.68 * M_PI;
            const double aEnd   = -0.36 * M_PI;
            cairo_arc(cr, pcx, pcy, pr, aStart, aEnd);
            cairo_stroke(cr);

            const double needleAngle = aStart + std::clamp(static_cast<double>(norm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, isLfe ? 0.92 : 0.82, isLfe ? 0.45 : 0.12, 0.12, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + pr * std::cos(needleAngle), pcy + pr * std::sin(needleAngle));
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 7.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_text_extents_t textExt;
            cairo_text_extents(cr, title, &textExt);
            cairo_move_to(cr, pcx - textExt.width * 0.5f, my + 13.0f);
            cairo_show_text(cr, title);
        cairo_new_path(cr);
        }
    };

    // 5. Center Control Console Section (Green Housing)
    const float cw = 186.0f;
    const float ch = h - 48.0f;
    const float cx = (w - cw) * 0.5f;
    const float cy = 24.0f;

    if (photoReal) {
        cairo_set_source_rgba(cr, 0.00, 0.82, 0.40, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.04, 0.45, 0.20, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, cx, cy, cw, ch);
        cairo_stroke(cr);
    }

    // In Center Console:
    // Meter 3: Center (C)
    const float cmw = 156.0f;
    const float cmh = 80.0f;
    const float cmx = cx + (cw - cmw) * 0.5f;
    const float cmy = cy + 10.0f;
    drawAnalogMeter(cmx, cmy, cmw, cmh, vuC, "CENTER (C)", false);

    // Alphanumeric VFD Readout (in between Center and LFE)
    const float dw = 126.0f;
    const float dh = 26.0f;
    const float dx = cx + (cw - dw) * 0.5f;
    const float dy = cmy + cmh + 8.0f;

    cairo_set_source_rgba(cr, 0.03, 0.05, 0.04, 1.0);
    cairo_rectangle(cr, dx, dy, dw, dh);
    cairo_fill(cr);

    cairo_set_line_width(cr, 1.2);
    cairo_set_source_rgba(cr, 0.12, 0.25, 0.18, 1.0);
    cairo_rectangle(cr, dx, dy, dw, dh);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13.0);
    if (photoReal) cairo_set_source_rgba(cr, 0.35, 1.0, 0.55, 1.0);
    else cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);

    const char* txt = displayText ? displayText : "5.1  +4";
    cairo_text_extents_t txtExt;
    cairo_text_extents(cr, txt, &txtExt);
    cairo_move_to(cr, dx + (dw - txtExt.width) * 0.5f, dy + 18.0f);
    cairo_show_text(cr, txt);
        cairo_new_path(cr);

    // Meter 4: Subwoofer / LFE (.1)
    const float lmy = dy + dh + 8.0f;
    drawAnalogMeter(cmx, lmy, cmw, cmh, vuLfe, "SUB / LFE (.1)", true);

    // 4 Control Pushbuttons (MODE, SOURCE, DOWN, UP)
    const char* btnLabels[] = { "MODE", "SOURCE", "DOWN", "UP" };
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 7.5);
    const float btnY = lmy + cmh + 14.0f;
    for (int i = 0; i < 4; ++i) {
        const float bxBtn = cx + 18.0f + i * 38.0f;

        if (photoReal) cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, btnLabels[i], &ext);
        cairo_move_to(cr, bxBtn + 14.0f - ext.width * 0.5f, btnY - 3.0f);
        cairo_show_text(cr, btnLabels[i]);
        cairo_new_path(cr);

        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_rectangle(cr, bxBtn, btnY, 28.0f, 20.0f);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.28, 0.30, 0.34, 1.0);
        cairo_rectangle(cr, bxBtn, btnY, 28.0f, 20.0f);
        cairo_stroke(cr);
    }

    // 4 Front-Panel TRS Test Jacks (C/LFE, AES, AUX, HDST)
    const char* jackLabels[] = { "C/LFE", "AES", "AUX", "HDST" };
    const float jackY = btnY + 38.0f;
    for (int i = 0; i < 4; ++i) {
        const float jx = cx + 28.0f + i * 38.0f;

        if (photoReal) cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, jackLabels[i], &ext);
        cairo_move_to(cr, jx - ext.width * 0.5f, jackY - 12.0f);
        cairo_show_text(cr, jackLabels[i]);
        cairo_new_path(cr);

        if (photoReal) {
            cairo_pattern_t* hexPat = cairo_pattern_create_radial(jx - 2, jackY - 2, 1, jx, jackY, 9);
            cairo_pattern_add_color_stop_rgba(hexPat, 0.0, 0.95, 0.96, 0.98, 1.0);
            cairo_pattern_add_color_stop_rgba(hexPat, 0.7, 0.70, 0.72, 0.75, 1.0);
            cairo_pattern_add_color_stop_rgba(hexPat, 1.0, 0.35, 0.37, 0.40, 1.0);
            cairo_set_source(cr, hexPat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jackY, 8.5, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(hexPat);

            cairo_set_source_rgba(cr, 0.03, 0.03, 0.04, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jackY, 3.8, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, jx, jackY, 8.0, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_arc(cr, jx, jackY, 3.5, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    // 6. Left Bay: Meter 1 (Left) & Meter 2 (Right)
    const float sideMeterW = 142.0f;
    const float sideMeterH = 92.0f;
    const float sideMeterY = 38.0f;

    drawAnalogMeter(70.0f, sideMeterY, sideMeterW, sideMeterH, vuL, "LEFT (L)", false);
    drawAnalogMeter(222.0f, sideMeterY, sideMeterW, sideMeterH, vuR, "RIGHT (R)", false);

    // Left Bay Green Underline & Silkscreen
    cairo_set_line_width(cr, 1.5);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_move_to(cr, 70.0f, 142.0f);
    cairo_line_to(cr, 364.0f, 142.0f);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, 160.0f, 156.0f);
    cairo_show_text(cr, "FRONT CHANNELS (L / R)");

    cairo_set_font_size(cr, 7.0);
    if (photoReal) cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
    else cairo_set_source_rgba(cr, 0.35, 0.35, 0.35, 1.0);
    cairo_move_to(cr, 152.0f, 170.0f);
    cairo_show_text(cr, "SMPTE CH 1/2 · 20Hz-20kHz");
        cairo_new_path(cr);

    // 7. Right Bay: Meter 5 (Left Surround) & Meter 6 (Right Surround)
    const float rightBayX1 = w - 364.0f;
    const float rightBayX2 = w - 212.0f;

    drawAnalogMeter(rightBayX1, sideMeterY, sideMeterW, sideMeterH, vuLs, "LEFT SURR (LS)", false);
    drawAnalogMeter(rightBayX2, sideMeterY, sideMeterW, sideMeterH, vuRs, "RIGHT SURR (RS)", false);

    // Right Bay Green Underline & Silkscreen
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, rightBayX1, 142.0f);
    cairo_line_to(cr, w - 70.0f, 142.0f);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, w - 280.0f, 156.0f);
    cairo_show_text(cr, "SURROUND CHANNELS (LS / RS)");

    cairo_set_font_size(cr, 7.0);
    if (photoReal) cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
    else cairo_set_source_rgba(cr, 0.35, 0.35, 0.35, 1.0);
    cairo_move_to(cr, w - 272.0f, 170.0f);
    cairo_show_text(cr, "SMPTE CH 5/6 · 20Hz-20kHz");
        cairo_new_path(cr);

    // 8. Bottom SELECT SERIES Accent Bar
    const float botY = h - 34.0f;
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.00, 0.82, 0.40, 1.0);
        cairo_rectangle(cr, 52.0f, botY, 96.0f, 14.0f);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_move_to(cr, 60.0f, botY + 10.5f);
        cairo_show_text(cr, "SELECT SERIES");
        cairo_new_path(cr);

        cairo_set_line_width(cr, 2.5);
        setColor(cr, Palette::WbsGreen);
        cairo_move_to(cr, 150.0f, botY + 7.0f);
        cairo_line_to(cr, w - 52.0f, botY + 7.0f);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 52.0f, botY, 96.0f, 14.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        cairo_move_to(cr, 60.0f, botY + 10.5f);
        cairo_show_text(cr, "SELECT SERIES");
        cairo_new_path(cr);

        cairo_move_to(cr, 150.0f, botY + 7.0f);
        cairo_line_to(cr, w - 52.0f, botY + 7.0f);
        cairo_stroke(cr);
    }
}

void SharedGraphicsCore::drawM405DPanel(
    cairo_t* cr,
    float w,
    float h,
    float vuNorm,
    float ppmNorm,
    float rangeDbm,
    int inputSel,
    int inputZ,
    bool hpFilter,
    float hdstVol,
    AestheticTheme theme)
{
    // =========================================================================
    // WARD-BECK SYSTEMS M405D EXTENDED RANGE VU AND PEAK PROGRAM METER
    // 2RU 19" DUAL ANALOG METER FRONT PANEL (1:1 HARDWARE REPLICA FROM 1984 PHOTO)
    // =========================================================================
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. 2RU 19" Rack Chassis (Ward-Beck Studio Cream / Putty Beige Enamel)
    if (photoReal) {
        cairo_pattern_t* chassisPat = cairo_pattern_create_linear(0, 0, 0, h);
        cairo_pattern_add_color_stop_rgba(chassisPat, 0.0, 0.90, 0.88, 0.84, 1.0); // Warm studio cream
        cairo_pattern_add_color_stop_rgba(chassisPat, 0.4, 0.87, 0.85, 0.81, 1.0);
        cairo_pattern_add_color_stop_rgba(chassisPat, 0.85, 0.83, 0.81, 0.77, 1.0);
        cairo_pattern_add_color_stop_rgba(chassisPat, 1.0, 0.78, 0.76, 0.72, 1.0);
        cairo_set_source(cr, chassisPat);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);
        cairo_pattern_destroy(chassisPat);

        // Rack Ear Slots (Four 2RU EIA standard slots)
        drawRackEarSlot(cr, 12.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, 12.0f, h - 32.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, h - 32.0f, 20.0f, 10.0f, true);

        // Rack ear division seams
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.60, 0.58, 0.55, 1.0);
        cairo_move_to(cr, 44.0f, 0.0f); cairo_line_to(cr, 44.0f, h);
        cairo_move_to(cr, w - 44.0f, 0.0f); cairo_line_to(cr, w - 44.0f, h);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr, 0.96, 0.95, 0.92, 0.8);
        cairo_move_to(cr, 45.0f, 0.0f); cairo_line_to(cr, 45.0f, h);
        cairo_move_to(cr, w - 43.0f, 0.0f); cairo_line_to(cr, w - 43.0f, h);
        cairo_stroke(cr);

        // Top edge bevel highlight & bottom shadow
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.98, 0.97, 0.95, 0.9);
        cairo_move_to(cr, 0, 1.0f); cairo_line_to(cr, w, 1.0f);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr, 0.50, 0.48, 0.45, 0.9);
        cairo_move_to(cr, 0, h - 1.0f); cairo_line_to(cr, w, h - 1.0f);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, w - 6, h - 6);
        cairo_stroke(cr);

        drawRackEarSlot(cr, 12.0f, 22.0f, 20.0f, 10.0f, false);
        drawRackEarSlot(cr, 12.0f, h - 32.0f, 20.0f, 10.0f, false);
        drawRackEarSlot(cr, w - 32.0f, 22.0f, 20.0f, 10.0f, false);
        drawRackEarSlot(cr, w - 32.0f, h - 32.0f, 20.0f, 10.0f, false);
    }

    // =========================================================================
    // 2. DUAL METERS ON THE LEFT HALF (VU & PPM SIDE-BY-SIDE)
    // =========================================================================
    const float meterY = 44.0f;
    const float meterW = 208.0f;
    const float meterH = 152.0f;

    // Helper lambda to draw authentic rectangular black meter casing with stepped tier
    auto drawMeterHousing = [&](float mx, float my, float mw, float mh) {
        if (photoReal) {
            // Main dark housing
            cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_fill(cr);

            // Lower stepped tier / shadow bar
            cairo_set_source_rgba(cr, 0.06, 0.06, 0.07, 1.0);
            cairo_rectangle(cr, mx, my + mh - 24.0f, mw, 24.0f);
            cairo_fill(cr);

            // Metallic outer bezel outline
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.28, 0.30, 0.34, 0.9);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);

            // Inner bezel bevel line
            cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
            cairo_rectangle(cr, mx + 5.0f, my + 5.0f, mw - 10.0f, mh - 32.0f);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);
            cairo_rectangle(cr, mx, my + mh - 24.0f, mw, 24.0f);
            cairo_stroke(cr);
        }
    };

    // -------------------------------------------------------------------------
    // 2a. METER 1: ANALOG VU METER (LEFT)
    // -------------------------------------------------------------------------
    const float vuX = 52.0f;
    drawMeterHousing(vuX, meterY, meterW, meterH);

    const float vuWinX = vuX + 7.0f;
    const float vuWinY = meterY + 7.0f;
    const float vuWinW = meterW - 14.0f;
    const float vuWinH = meterH - 36.0f;

    cairo_save(cr);
    cairo_rectangle(cr, vuWinX, vuWinY, vuWinW, vuWinH);
    cairo_clip(cr);

    // Warm Golden-Amber Illuminated Dial Face (Matches incandescent lamp in photo)
    if (photoReal) {
        cairo_pattern_t* vuFace = cairo_pattern_create_radial(vuWinX + vuWinW * 0.5f, vuWinY + 20.0f, 10.0f, vuWinX + vuWinW * 0.5f, vuWinY + vuWinH * 0.5f, vuWinW * 0.7f);
        cairo_pattern_add_color_stop_rgba(vuFace, 0.0, 1.00, 0.94, 0.68, 1.0); // Warm yellow lamp highlight
        cairo_pattern_add_color_stop_rgba(vuFace, 0.6, 0.98, 0.86, 0.55, 1.0);
        cairo_pattern_add_color_stop_rgba(vuFace, 1.0, 0.92, 0.76, 0.42, 1.0); // Golden amber edge
        cairo_set_source(cr, vuFace);
        cairo_paint(cr);
        cairo_pattern_destroy(vuFace);
    } else {
        cairo_set_source_rgba(cr, 0.99, 0.99, 0.99, 1.0);
        cairo_paint(cr);
    }

    const float vuCx = vuWinX + vuWinW * 0.5f;
    const float vuCy = vuWinY + vuWinH * 1.12f;
    const float vuR = vuWinH * 0.92f;
    const double vuStartA = -0.66 * M_PI;
    const double vuZeroA  = -0.428 * M_PI;
    const double vuEndA   = -0.34 * M_PI;

    // Scale Arcs (VU: Black -20 to 0, Red 0 to +3)
    cairo_set_line_width(cr, 2.0);
    cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 1.0);
    cairo_arc(cr, vuCx, vuCy, vuR, vuStartA, vuZeroA);
    cairo_stroke(cr);

    cairo_set_line_width(cr, 2.4);
    cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
    cairo_arc(cr, vuCx, vuCy, vuR, vuZeroA, vuEndA);
    cairo_stroke(cr);

    // Inner % modulation arc
    cairo_set_line_width(cr, 1.0);
    cairo_set_source_rgba(cr, 0.20, 0.20, 0.22, 1.0);
    cairo_arc(cr, vuCx, vuCy, vuR - 12.0f, vuStartA, vuZeroA);
    cairo_stroke(cr);
    cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
    cairo_arc(cr, vuCx, vuCy, vuR - 12.0f, vuZeroA, vuEndA);
    cairo_stroke(cr);

    // VU Ticks & Numbers
    struct VuTickSpec { float db; const char* lbl; bool isRed; };
    const VuTickSpec vuTicks[] = {
        { -20.0f, "20", false },
        { -10.0f, "10", false },
        { -7.0f,  "7",  false },
        { -5.0f,  "5",  false },
        { -3.0f,  "3",  false },
        { -2.0f,  "2",  false },
        { -1.0f,  "1",  false },
        { 0.0f,   "0",  false },
        { 1.0f,   "1",  true  },
        { 2.0f,   "2",  true  },
        { 3.0f,   "3",  true  }
    };

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    for (const auto& t : vuTicks) {
        const float norm = (t.db + 20.0f) / 23.0f;
        const double a = vuStartA + norm * (vuEndA - vuStartA);
        const float cosA = static_cast<float>(std::cos(a));
        const float sinA = static_cast<float>(std::sin(a));

        if (t.isRed) cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
        else cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 1.0);

        cairo_set_line_width(cr, (t.db == 0.0f || t.db == -20.0f) ? 1.8 : 1.0);
        cairo_move_to(cr, vuCx + (vuR - 1.0f) * cosA, vuCy + (vuR - 1.0f) * sinA);
        cairo_line_to(cr, vuCx + (vuR - 7.0f) * cosA, vuCy + (vuR - 7.0f) * sinA);
        cairo_stroke(cr);

        cairo_set_font_size(cr, (t.db == 0.0f) ? 7.5 : 6.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, t.lbl, &ext);
        cairo_move_to(cr, vuCx + (vuR - 14.0f) * cosA - ext.width * 0.5f, vuCy + (vuR - 14.0f) * sinA + ext.height * 0.4f);
        cairo_show_text(cr, t.lbl);
    }

    // % Modulation Numerals on Inner Arc
    const char* modLabels[] = { "0", "20", "40", "60", "80", "100" };
    const float modNorms[]  = { 0.0f, 0.435f, 0.652f, 0.76f, 0.826f, 0.87f };
    cairo_set_font_size(cr, 5.0);
    cairo_set_source_rgba(cr, 0.25, 0.25, 0.28, 1.0);
    for (int i = 0; i < 6; ++i) {
        const double a = vuStartA + modNorms[i] * (vuEndA - vuStartA);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, modLabels[i], &ext);
        cairo_move_to(cr, vuCx + (vuR - 19.0f) * std::cos(a) - ext.width * 0.5f, vuCy + (vuR - 19.0f) * std::sin(a) + ext.height * 0.4f);
        cairo_show_text(cr, modLabels[i]);
    }

    // "WARD-BECK" Script Logo in center
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 6.5);
    cairo_set_source_rgba(cr, 0.35, 0.32, 0.28, 1.0);
    cairo_text_extents_t wbExt;
    cairo_text_extents(cr, "WARD-BECK", &wbExt);
    cairo_move_to(cr, vuCx - wbExt.width * 0.5f, vuWinY + vuWinH * 0.52f);
    cairo_show_text(cr, "WARD-BECK");

    // VU Pointer Needle
    const float clampedVu = std::clamp(vuNorm, 0.0f, 1.0f);
    const double vuNeedleA = vuStartA + clampedVu * (vuEndA - vuStartA);
    const float vuNeedleCos = static_cast<float>(std::cos(vuNeedleA));
    const float vuNeedleSin = static_cast<float>(std::sin(vuNeedleA));

    if (photoReal) {
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.30, 0.25, 0.15, 0.35);
        cairo_move_to(cr, vuCx + 2.0f, vuCy + 2.0f);
        cairo_line_to(cr, vuCx + 2.0f + (vuR - 4.0f) * vuNeedleCos, vuCy + 2.0f + (vuR - 4.0f) * vuNeedleSin);
        cairo_stroke(cr);
    }

    cairo_set_line_width(cr, 1.4);
    cairo_set_source_rgba(cr, 0.08, 0.08, 0.10, 1.0);
    cairo_move_to(cr, vuCx, vuCy);
    cairo_line_to(cr, vuCx + (vuR - 4.0f) * vuNeedleCos, vuCy + (vuR - 4.0f) * vuNeedleSin);
    cairo_stroke(cr);

    // Knife-edge spade pointer tip
    cairo_set_line_width(cr, 2.4);
    cairo_move_to(cr, vuCx + (vuR - 14.0f) * vuNeedleCos, vuCy + (vuR - 14.0f) * vuNeedleSin);
    cairo_line_to(cr, vuCx + (vuR - 4.0f) * vuNeedleCos, vuCy + (vuR - 4.0f) * vuNeedleSin);
    cairo_stroke(cr);

    // Pivot hub
    cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 1.0);
    cairo_arc(cr, vuCx, vuCy, 11.0f, 0, 2 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);

    // -------------------------------------------------------------------------
    // 2b. METER 2: ANALOG PPM METER (RIGHT, IMMEDIATELY BESIDE VU METER)
    // -------------------------------------------------------------------------
    const float ppmX = 268.0f;
    drawMeterHousing(ppmX, meterY, meterW, meterH);

    const float ppmWinX = ppmX + 7.0f;
    const float ppmWinY = meterY + 7.0f;
    const float ppmWinW = meterW - 14.0f;
    const float ppmWinH = meterH - 36.0f;

    cairo_save(cr);
    cairo_rectangle(cr, ppmWinX, ppmWinY, ppmWinW, ppmWinH);
    cairo_clip(cr);

    // Deep Matte Black Dial Face (Matches authentic photo)
    if (photoReal) {
        cairo_pattern_t* ppmFace = cairo_pattern_create_radial(ppmWinX + ppmWinW * 0.5f, ppmWinY + ppmWinH * 0.4f, 10.0f, ppmWinX + ppmWinW * 0.5f, ppmWinY + ppmWinH * 0.5f, ppmWinW * 0.75f);
        cairo_pattern_add_color_stop_rgba(ppmFace, 0.0, 0.15, 0.155, 0.17, 1.0);
        cairo_pattern_add_color_stop_rgba(ppmFace, 0.8, 0.08, 0.085, 0.095, 1.0);
        cairo_pattern_add_color_stop_rgba(ppmFace, 1.0, 0.05, 0.05, 0.06, 1.0);
        cairo_set_source(cr, ppmFace);
        cairo_paint(cr);
        cairo_pattern_destroy(ppmFace);
    } else {
        cairo_set_source_rgba(cr, 0.99, 0.99, 0.99, 1.0);
        cairo_paint(cr);
    }

    const float ppmCx = ppmWinX + ppmWinW * 0.5f;
    const float ppmCy = ppmWinY + ppmWinH * 1.12f;
    const float ppmR = ppmWinH * 0.92f;
    const double ppmStartA = -0.66 * M_PI;
    const double ppmZeroA  = -0.50 * M_PI; // Center top is 0 dB PPM
    const double ppmEndA   = -0.34 * M_PI;

    // White Scale Arc (-12 to 0 dB)
    cairo_set_line_width(cr, 2.0);
    if (photoReal) cairo_set_source_rgba(cr, 0.96, 0.96, 0.98, 1.0);
    else cairo_set_source_rgba(cr, 0.12, 0.12, 0.12, 1.0);
    cairo_arc(cr, ppmCx, ppmCy, ppmR, ppmStartA, ppmZeroA);
    cairo_stroke(cr);

    // Red Scale Arc (0 to +12 dB)
    cairo_set_line_width(cr, 2.4);
    cairo_set_source_rgba(cr, 0.95, 0.18, 0.18, 1.0);
    cairo_arc(cr, ppmCx, ppmCy, ppmR, ppmZeroA, ppmEndA);
    cairo_stroke(cr);

    // PPM Scale Ticks & Numerals (-12 to +12 dB)
    struct PpmTickSpec { float db; const char* lbl; bool isRed; };
    const PpmTickSpec ppmTicks[] = {
        { -12.0f, "-12", false },
        { -8.0f,  "-8",  false },
        { -6.0f,  "-6",  false },
        { -4.0f,  "-4",  false },
        { -2.0f,  "-2",  false },
        { 0.0f,   "0",   false },
        { 2.0f,   "+2",  true  },
        { 4.0f,   "+4",  true  },
        { 6.0f,   "+6",  true  },
        { 8.0f,   "+8",  true  },
        { 12.0f,  "+12", true  }
    };

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    for (const auto& t : ppmTicks) {
        const float norm = (t.db + 12.0f) / 24.0f;
        const double a = ppmStartA + norm * (ppmEndA - ppmStartA);
        const float cosA = static_cast<float>(std::cos(a));
        const float sinA = static_cast<float>(std::sin(a));

        if (t.isRed) {
            cairo_set_source_rgba(cr, 0.95, 0.18, 0.18, 1.0);
        } else if (photoReal) {
            cairo_set_source_rgba(cr, 0.96, 0.96, 0.98, 1.0);
        } else {
            cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
        }

        cairo_set_line_width(cr, (t.db == 0.0f || t.db == -12.0f || t.db == 12.0f) ? 1.8 : 1.0);
        cairo_move_to(cr, ppmCx + (ppmR - 1.0f) * cosA, ppmCy + (ppmR - 1.0f) * sinA);
        cairo_line_to(cr, ppmCx + (ppmR - 7.0f) * cosA, ppmCy + (ppmR - 7.0f) * sinA);
        cairo_stroke(cr);

        cairo_set_font_size(cr, (t.db == 0.0f) ? 7.5 : 6.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, t.lbl, &ext);
        cairo_move_to(cr, ppmCx + (ppmR - 15.0f) * cosA - ext.width * 0.5f, ppmCy + (ppmR - 15.0f) * sinA + ext.height * 0.4f);
        cairo_show_text(cr, t.lbl);
    }

    // "PPM" and "WARD-BECK" in center
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 7.5);
    if (photoReal) cairo_set_source_rgba(cr, 0.92, 0.92, 0.95, 1.0);
    else cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
    cairo_text_extents_t ppmExt;
    cairo_text_extents(cr, "PPM", &ppmExt);
    cairo_move_to(cr, ppmCx - ppmExt.width * 0.5f, ppmWinY + ppmWinH * 0.44f);
    cairo_show_text(cr, "PPM");

    cairo_set_font_size(cr, 5.5);
    if (photoReal) cairo_set_source_rgba(cr, 0.70, 0.70, 0.74, 1.0);
    else cairo_set_source_rgba(cr, 0.35, 0.35, 0.38, 1.0);
    cairo_text_extents_t ppmWbExt;
    cairo_text_extents(cr, "WARD-BECK", &ppmWbExt);
    cairo_move_to(cr, ppmCx - ppmWbExt.width * 0.5f, ppmWinY + ppmWinH * 0.54f);
    cairo_show_text(cr, "WARD-BECK");

    // PPM Pointer Needle (Crisp White with high-visibility pointer tip)
    const float clampedPpm = std::clamp(ppmNorm, 0.0f, 1.0f);
    const double ppmNeedleA = ppmStartA + clampedPpm * (ppmEndA - ppmStartA);
    const float ppmNeedleCos = static_cast<float>(std::cos(ppmNeedleA));
    const float ppmNeedleSin = static_cast<float>(std::sin(ppmNeedleA));

    if (photoReal) {
        cairo_set_line_width(cr, 1.6);
        cairo_set_source_rgba(cr, 0.02, 0.02, 0.03, 0.5);
        cairo_move_to(cr, ppmCx + 2.0f, ppmCy + 2.0f);
        cairo_line_to(cr, ppmCx + 2.0f + (ppmR - 4.0f) * ppmNeedleCos, ppmCy + 2.0f + (ppmR - 4.0f) * ppmNeedleSin);
        cairo_stroke(cr);
    }

    cairo_set_line_width(cr, 1.4);
    cairo_set_source_rgba(cr, 0.96, 0.96, 0.98, 1.0);
    cairo_move_to(cr, ppmCx, ppmCy);
    cairo_line_to(cr, ppmCx + (ppmR - 4.0f) * ppmNeedleCos, ppmCy + (ppmR - 4.0f) * ppmNeedleSin);
    cairo_stroke(cr);

    // Pivot hub
    cairo_set_source_rgba(cr, 0.12, 0.12, 0.14, 1.0);
    cairo_arc(cr, ppmCx, ppmCy, 11.0f, 0, 2 * M_PI);
    cairo_fill(cr);

    cairo_restore(cr);

    // =========================================================================
    // 3. CENTER SECTION: THE AUTHENTIC "RANGE" ATTENUATOR KNOB & DIAL
    // (Matches exact photo: - 0 +, 2 4 6 8, 10, 20, 30 on +, 10, 20, 30, 40, 50 on -)
    // =========================================================================
    const float attenCx = 552.0f;
    const float attenCy = 118.0f;
    const float dialInnerR = 40.0f;
    const float dialOuterR = 56.0f;

    // Header Label: RANGE
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 9.5);
    cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
    cairo_text_extents_t rExt;
    cairo_text_extents(cr, "RANGE", &rExt);
    cairo_move_to(cr, attenCx - rExt.width * 0.5f, attenCy - dialOuterR - 18.0f);
    cairo_show_text(cr, "RANGE");

    // Subtitle under RANGE: -  0  +
    cairo_set_font_size(cr, 8.5);
    cairo_text_extents_t zeroSubExt;
    cairo_text_extents(cr, "-  0  +", &zeroSubExt);
    cairo_move_to(cr, attenCx - zeroSubExt.width * 0.5f, attenCy - dialOuterR - 7.0f);
    cairo_show_text(cr, "-  0  +");

    // Stepped Radial Scale Calculation:
    // 0 dBm is at top center: angle = -PI/2 (-90 degrees).
    // Angular scale: 4.0 degrees per dB (8.0 degrees per 2 dB step).
    // Positive (+ dBm) rotates clockwise (+ angle).
    // Negative (- dBm) rotates counter-clockwise (- angle).
    const double degToRad = M_PI / 180.0;
    const double angleZero = -0.5 * M_PI;

    // Draw Ticks and Numerals for the Positive side (0 to +30 dBm in 2 dB steps)
    for (int db = 0; db <= 30; db += 2) {
        const double a = angleZero + (db * 4.0) * degToRad;
        const float cosA = static_cast<float>(std::cos(a));
        const float sinA = static_cast<float>(std::sin(a));

        const bool isMajor = (db % 10 == 0);
        const float r1 = dialInnerR + 2.0f;
        const float r2 = isMajor ? (dialInnerR + 11.0f) : (dialInnerR + 6.0f);

        cairo_set_line_width(cr, isMajor ? 1.6 : 0.9);
        cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
        cairo_move_to(cr, attenCx + r1 * cosA, attenCy + r1 * sinA);
        cairo_line_to(cr, attenCx + r2 * cosA, attenCy + r2 * sinA);
        cairo_stroke(cr);

        // Numerals
        if (db == 0) {
            // 0 tick is drawn long straight up
        } else if (isMajor) {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "%d", db);
            cairo_set_font_size(cr, 8.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, buf, &ext);
            const float numR = dialInnerR + 18.0f;
            cairo_move_to(cr, attenCx + numR * cosA - ext.width * 0.5f, attenCy + numR * sinA + ext.height * 0.4f);
            cairo_show_text(cr, buf);
        } else {
            // Intermediate ticks show 2, 4, 6, 8 (as seen in photo uploaded_media_0_1794373274233.png!)
            char digit[4];
            std::snprintf(digit, sizeof(digit), "%d", db % 10);
            cairo_set_font_size(cr, 5.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, digit, &ext);
            const float numR = dialInnerR + 11.0f;
            cairo_move_to(cr, attenCx + numR * cosA - ext.width * 0.5f, attenCy + numR * sinA + ext.height * 0.4f);
            cairo_show_text(cr, digit);
        }
    }

    // Draw Ticks and Numerals for the Negative side (0 to -50 dBm in 2 dB steps)
    for (int db = 2; db <= 50; db += 2) {
        const double a = angleZero - (db * 4.0) * degToRad;
        const float cosA = static_cast<float>(std::cos(a));
        const float sinA = static_cast<float>(std::sin(a));

        const bool isMajor = (db % 10 == 0);
        const float r1 = dialInnerR + 2.0f;
        const float r2 = isMajor ? (dialInnerR + 11.0f) : (dialInnerR + 6.0f);

        cairo_set_line_width(cr, isMajor ? 1.6 : 0.9);
        cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
        cairo_move_to(cr, attenCx + r1 * cosA, attenCy + r1 * sinA);
        cairo_line_to(cr, attenCx + r2 * cosA, attenCy + r2 * sinA);
        cairo_stroke(cr);

        // Numerals
        if (isMajor) {
            char buf[8];
            std::snprintf(buf, sizeof(buf), "%d", db);
            cairo_set_font_size(cr, 8.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, buf, &ext);
            const float numR = dialInnerR + 18.0f;
            cairo_move_to(cr, attenCx + numR * cosA - ext.width * 0.5f, attenCy + numR * sinA + ext.height * 0.4f);
            cairo_show_text(cr, buf);
        } else {
            // Intermediate ticks show 2, 4, 6, 8
            char digit[4];
            std::snprintf(digit, sizeof(digit), "%d", db % 10);
            cairo_set_font_size(cr, 5.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, digit, &ext);
            const float numR = dialInnerR + 11.0f;
            cairo_move_to(cr, attenCx + numR * cosA - ext.width * 0.5f, attenCy + numR * sinA + ext.height * 0.4f);
            cairo_show_text(cr, digit);
        }
    }

    // Bottom Label: (dBm)
    cairo_set_font_size(cr, 8.0);
    cairo_text_extents_t dbmExt;
    cairo_text_extents(cr, "(dBm)", &dbmExt);
    cairo_move_to(cr, attenCx - dbmExt.width * 0.5f, attenCy + dialOuterR + 14.0f);
    cairo_show_text(cr, "(dBm)");

    // -------------------------------------------------------------------------
    // The Authentic Large Collet Knob with Raised Pointer Fin
    // (Exact match to uploaded_media_0_1794373274233.png)
    // -------------------------------------------------------------------------
    const float knobR = 25.0f;
    const float clampedRange = std::clamp(rangeDbm, -50.0f, 30.0f);
    // Pointer angle: 0 dBm = -PI/2.
    const double pointerAngle = angleZero + (clampedRange * 4.0) * degToRad;
    const float pCos = static_cast<float>(std::cos(pointerAngle));
    const float pSin = static_cast<float>(std::sin(pointerAngle));

    if (photoReal) {
        // Drop shadow under knob
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.35);
        cairo_arc(cr, attenCx + 3.0f, attenCy + 4.0f, knobR + 2.0f, 0, 2 * M_PI);
        cairo_fill(cr);

        // Skirt ring
        cairo_pattern_t* skirtPat = cairo_pattern_create_radial(attenCx - 3.0f, attenCy - 3.0f, 3.0f, attenCx, attenCy, knobR + 3.0f);
        cairo_pattern_add_color_stop_rgba(skirtPat, 0.0, 0.32, 0.34, 0.37, 1.0);
        cairo_pattern_add_color_stop_rgba(skirtPat, 0.7, 0.18, 0.19, 0.21, 1.0);
        cairo_pattern_add_color_stop_rgba(skirtPat, 1.0, 0.10, 0.11, 0.12, 1.0);
        cairo_set_source(cr, skirtPat);
        cairo_arc(cr, attenCx, attenCy, knobR + 3.0f, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(skirtPat);

        // Main cylindrical knob body
        cairo_pattern_t* knobBody = cairo_pattern_create_radial(attenCx - 5.0f, attenCy - 5.0f, 3.0f, attenCx, attenCy, knobR);
        cairo_pattern_add_color_stop_rgba(knobBody, 0.0, 0.28, 0.29, 0.32, 1.0);
        cairo_pattern_add_color_stop_rgba(knobBody, 0.6, 0.17, 0.18, 0.20, 1.0);
        cairo_pattern_add_color_stop_rgba(knobBody, 1.0, 0.10, 0.10, 0.12, 1.0);
        cairo_set_source(cr, knobBody);
        cairo_arc(cr, attenCx, attenCy, knobR, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(knobBody);

        // Raised pointer wing / fin ridge
        cairo_save(cr);
        cairo_translate(cr, attenCx, attenCy);
        cairo_rotate(cr, pointerAngle + 0.5 * M_PI); // Rotate so pointer points along -y
        cairo_set_source_rgba(cr, 0.22, 0.23, 0.26, 1.0);
        cairo_rectangle(cr, -3.5f, -knobR - 4.0f, 7.0f, knobR * 1.6f);
        cairo_fill(cr);

        // Crisp White Pointer Index Line running across the fin
        cairo_set_line_width(cr, 2.2);
        cairo_set_source_rgba(cr, 0.98, 0.98, 1.0, 1.0);
        cairo_move_to(cr, 0.0f, -knobR - 4.0f);
        cairo_line_to(cr, 0.0f, 6.0f);
        cairo_stroke(cr);
        cairo_restore(cr);
    } else {
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_arc(cr, attenCx, attenCy, knobR, 0, 2 * M_PI);
        cairo_stroke(cr);
        cairo_arc(cr, attenCx, attenCy, knobR + 3.0f, 0, 2 * M_PI);
        cairo_stroke(cr);

        cairo_set_line_width(cr, 2.2);
        cairo_move_to(cr, attenCx, attenCy);
        cairo_line_to(cr, attenCx + (knobR + 4.0f) * pCos, attenCy + (knobR + 4.0f) * pSin);
        cairo_stroke(cr);
    }

    // =========================================================================
    // 4. RIGHT SECTION: TALLIES, 4 PUSHBUTTONS, WBS LOGO, AND JACKS
    // =========================================================================

    // 4a. Red Illuminated Tally Annunciator Display Bar
    const float tallyX = 648.0f;
    const float tallyY = 56.0f;
    const float tallyW = 144.0f;
    const float tallyH = 22.0f;

    if (photoReal) {
        // Deep ruby / smoked red housing bezel
        cairo_set_source_rgba(cr, 0.08, 0.02, 0.02, 1.0);
        cairo_rectangle(cr, tallyX, tallyY, tallyW, tallyH);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.35, 0.10, 0.10, 0.9);
        cairo_rectangle(cr, tallyX, tallyY, tallyW, tallyH);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, tallyX, tallyY, tallyW, tallyH);
        cairo_stroke(cr);
    }

    struct TallyItem {
        const char* text;
        bool active;
    };
    const TallyItem tallies[4] = {
        { (inputSel == 0 ? "A" : "B"), true },
        { "BRIDGE", (inputZ == 0) },
        { "600",    (inputZ == 1) },
        { (hpFilter ? "FILTER" : "OUT"), true }
    };

    const float segW = (tallyW - 8.0f) / 4.0f;
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 6.8);

    for (int i = 0; i < 4; ++i) {
        const float sx = tallyX + 2.0f + i * (segW + 1.5f);
        const float sy = tallyY + 2.0f;
        const float sh = tallyH - 4.0f;

        if (photoReal) {
            if (tallies[i].active) {
                // Bright glowing ruby-red backlit segment (matches photo uploaded_media_1_1794373274233.png)
                cairo_set_source_rgba(cr, 0.92, 0.10, 0.10, 1.0);
                cairo_rectangle(cr, sx, sy, segW, sh);
                cairo_fill(cr);

                // Glow aura
                cairo_set_line_width(cr, 1.0);
                cairo_set_source_rgba(cr, 1.0, 0.40, 0.40, 0.8);
                cairo_rectangle(cr, sx, sy, segW, sh);
                cairo_stroke(cr);

                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0); // White illuminated text
            } else {
                cairo_set_source_rgba(cr, 0.16, 0.04, 0.04, 1.0);
                cairo_rectangle(cr, sx, sy, segW, sh);
                cairo_fill(cr);

                cairo_set_source_rgba(cr, 0.45, 0.15, 0.15, 1.0); // Dimmed red text
            }
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, sx, sy, segW, sh);
            cairo_stroke(cr);
            cairo_set_source_rgba(cr, tallies[i].active ? 0.08 : 0.55, 0.08, 0.08, 1.0);
        }

        cairo_text_extents_t ext;
        cairo_text_extents(cr, tallies[i].text, &ext);
        cairo_move_to(cr, sx + (segW - ext.width) * 0.5f, sy + (sh + ext.height) * 0.5f);
        cairo_show_text(cr, tallies[i].text);
    }

    // 4b. Row of 4 Pushbuttons (3 Black + 1 RED for HP FILTER)
    // Matches photo:
    // SEL         --- INPUT ---       HP
    //             - - - Z - - -     FILTER
    // [black]       [black] [black]   [RED]
    const float btnY = 118.0f;
    const float btnR = 7.5f;

    struct BtnPos {
        float cx;
        bool isRed;
        bool active;
    };
    const BtnPos buttonRow[4] = {
        { 658.0f, false, (inputSel == 1) }, // SEL
        { 696.0f, false, (inputZ == 0) },   // INPUT Z: Bridge
        { 734.0f, false, (inputZ == 1) },   // INPUT Z: 600
        { 772.0f, true,  hpFilter }         // HP FILTER (RED BUTTON)
    };

    // Silkscreen Text above buttons
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 6.5);
    cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);

    // Label above SEL
    cairo_text_extents_t selExt;
    cairo_text_extents(cr, "SEL", &selExt);
    cairo_move_to(cr, buttonRow[0].cx - selExt.width * 0.5f, btnY - 14.0f);
    cairo_show_text(cr, "SEL");

    // Label spanning INPUT Z
    cairo_set_font_size(cr, 6.0);
    cairo_text_extents_t inExt;
    cairo_text_extents(cr, "--- INPUT ---", &inExt);
    const float inMidX = (buttonRow[1].cx + buttonRow[2].cx) * 0.5f;
    cairo_move_to(cr, inMidX - inExt.width * 0.5f, btnY - 20.0f);
    cairo_show_text(cr, "--- INPUT ---");

    cairo_text_extents_t zExt;
    cairo_text_extents(cr, "— Z —", &zExt);
    cairo_move_to(cr, inMidX - zExt.width * 0.5f, btnY - 12.0f);
    cairo_show_text(cr, "— Z —");

    // Label above HP FILTER
    cairo_set_font_size(cr, 6.0);
    cairo_text_extents_t hpExt;
    cairo_text_extents(cr, "HP", &hpExt);
    cairo_move_to(cr, buttonRow[3].cx - hpExt.width * 0.5f, btnY - 18.0f);
    cairo_show_text(cr, "HP");

    cairo_text_extents_t fltExt;
    cairo_text_extents(cr, "FILTER", &fltExt);
    cairo_move_to(cr, buttonRow[3].cx - fltExt.width * 0.5f, btnY - 10.0f);
    cairo_show_text(cr, "FILTER");

    // Render each pushbutton
    for (int i = 0; i < 4; ++i) {
        const float bcx = buttonRow[i].cx;
        const float bcy = btnY;

        if (photoReal) {
            // Bezel collar
            cairo_set_source_rgba(cr, 0.18, 0.18, 0.20, 1.0);
            cairo_arc(cr, bcx, bcy, btnR + 2.0f, 0, 2 * M_PI);
            cairo_fill(cr);

            // Button cap: Button 4 is RED, others are dark slate/black
            cairo_pattern_t* bPat = cairo_pattern_create_radial(bcx - 2.0f, bcy - 2.0f, 2.0f, bcx, bcy, btnR);
            if (buttonRow[i].isRed) {
                // Red button cap
                if (buttonRow[i].active) {
                    cairo_pattern_add_color_stop_rgba(bPat, 0.0, 1.0, 0.35, 0.35, 1.0);
                    cairo_pattern_add_color_stop_rgba(bPat, 0.7, 0.88, 0.12, 0.12, 1.0);
                    cairo_pattern_add_color_stop_rgba(bPat, 1.0, 0.60, 0.05, 0.05, 1.0);
                } else {
                    cairo_pattern_add_color_stop_rgba(bPat, 0.0, 0.85, 0.20, 0.20, 1.0);
                    cairo_pattern_add_color_stop_rgba(bPat, 0.7, 0.70, 0.10, 0.10, 1.0);
                    cairo_pattern_add_color_stop_rgba(bPat, 1.0, 0.45, 0.05, 0.05, 1.0);
                }
            } else {
                // Black button cap
                cairo_pattern_add_color_stop_rgba(bPat, 0.0, 0.32, 0.34, 0.38, 1.0);
                cairo_pattern_add_color_stop_rgba(bPat, 0.7, 0.16, 0.17, 0.19, 1.0);
                cairo_pattern_add_color_stop_rgba(bPat, 1.0, 0.08, 0.08, 0.10, 1.0);
            }
            cairo_set_source(cr, bPat);
            cairo_arc(cr, bcx, bcy, btnR, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(bPat);

            // Chamfer highlight
            cairo_set_line_width(cr, 0.8);
            cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.4);
            cairo_arc(cr, bcx, bcy, btnR - 1.0f, -0.75 * M_PI, 0.25 * M_PI);
            cairo_stroke(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_arc(cr, bcx, bcy, btnR, 0, 2 * M_PI);
            cairo_stroke(cr);
            if (buttonRow[i].isRed) {
                cairo_arc(cr, bcx, bcy, btnR - 2.5f, 0, 2 * M_PI);
                cairo_stroke(cr);
            }
        }
    }

    // 4c. [WBS] Stadium Oval Logo and M405D Model Code
    // Matches photo uploaded_media_1_1794373274233.png
    const float logoCx = 716.0f;
    const float logoCy = 166.0f;
    const float logoW = 54.0f;
    const float logoH = 20.0f;
    const float logoR = 7.0f;

    // Stadium rounded rectangle border around WBS
    cairo_set_line_width(cr, 1.6);
    cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, logoCx + logoW * 0.5f - logoR, logoCy - logoH * 0.5f + logoR, logoR, -M_PI_2, 0);
    cairo_arc(cr, logoCx + logoW * 0.5f - logoR, logoCy + logoH * 0.5f - logoR, logoR, 0, M_PI_2);
    cairo_arc(cr, logoCx - logoW * 0.5f + logoR, logoCy + logoH * 0.5f - logoR, logoR, M_PI_2, M_PI);
    cairo_arc(cr, logoCx - logoW * 0.5f + logoR, logoCy - logoH * 0.5f + logoR, logoR, M_PI, -M_PI_2);
    cairo_close_path(cr);
    cairo_stroke(cr);

    // WBS text inside stadium box
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.0);
    cairo_text_extents_t wbsExt;
    cairo_text_extents(cr, "WBS", &wbsExt);
    cairo_move_to(cr, logoCx - wbsExt.width * 0.5f, logoCy + wbsExt.height * 0.4f);
    cairo_show_text(cr, "WBS");

    // M405D text below logo
    cairo_set_font_size(cr, 9.0);
    cairo_text_extents_t m405Ext;
    cairo_text_extents(cr, "M405D", &m405Ext);
    cairo_move_to(cr, logoCx - m405Ext.width * 0.5f, logoCy + logoH * 0.5f + 14.0f);
    cairo_show_text(cr, "M405D");

    // 4d. Far Right 1/4" Patch & Monitoring Jacks (INPUT & HDST)
    // Matches photo uploaded_media_1_1794373274233.png
    const float jackX = 824.0f;

    auto drawJack14 = [&](float jx, float jy, const char* label) {
        // Label above jack
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 6.8);
        cairo_set_source_rgba(cr, 0.10, 0.10, 0.12, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, label, &ext);
        cairo_move_to(cr, jx - ext.width * 0.5f, jy - 14.0f);
        cairo_show_text(cr, label);

        if (photoReal) {
            // Hexagonal silver nut
            const float nr = 9.5f;
            cairo_set_source_rgba(cr, 0.68, 0.70, 0.74, 1.0);
            for (int k = 0; k < 6; ++k) {
                const double ha = k * (M_PI / 3.0);
                const float hx = jx + nr * static_cast<float>(std::cos(ha));
                const float hy = jy + nr * static_cast<float>(std::sin(ha));
                if (k == 0) cairo_move_to(cr, hx, hy);
                else cairo_line_to(cr, hx, hy);
            }
            cairo_close_path(cr);
            cairo_fill(cr);

            // Bevel rim
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.88, 0.90, 0.94, 0.9);
            cairo_arc(cr, jx, jy, 6.5f, 0, 2 * M_PI);
            cairo_stroke(cr);

            // Aperture hole (1/4")
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
            cairo_arc(cr, jx, jy, 4.0f, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_arc(cr, jx, jy, 8.5f, 0, 2 * M_PI);
            cairo_stroke(cr);
            cairo_arc(cr, jx, jy, 4.0f, 0, 2 * M_PI);
            cairo_stroke(cr);
        }
    };

    drawJack14(jackX, 86.0f, "INPUT");
    drawJack14(jackX, 144.0f, "HDST");

    // Theme Toggle and Web Remote Badges (Bottom deck)
    const Rect themeRect{ 740.0f, h - 24.0f, 100.0f, 18.0f };
    const Rect webRect{ 560.0f, h - 24.0f, 160.0f, 18.0f };
    drawThemeToggle(cr, themeRect, theme);
    drawWebRemoteBadge(cr, webRect, theme, "M405D");
}

void SharedGraphicsCore::drawM466Strip(
    cairo_t* cr,
    float ox,
    float oy,
    float w,
    float h,
    const char* channelLabel,
    float limThld,
    float sensDb,
    float limRls,
    float dsFreq,
    float compThld,
    float compSlope,
    float compRls,
    bool limIn,
    bool dsIn,
    bool grVuMode,
    bool compIn,
    bool insIn,
    bool led6,
    bool led12,
    AestheticTheme theme)
{
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Module Faceplate Background
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.92, 0.93, 0.94, 1.0); // WBS Classic Off-White/Satin Aluminum
        cairo_rectangle(cr, ox, oy, w, h);
        cairo_fill(cr);

        // Dark outer chassis bezel
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.15, 0.16, 0.18, 1.0);
        cairo_rectangle(cr, ox + 1.0f, oy + 1.0f, w - 2.0f, h - 2.0f);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, ox, oy, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, ox + 2.0f, oy + 2.0f, w - 4.0f, h - 4.0f);
        cairo_stroke(cr);
    }

    // Top Header: "WBS" (left), Top Mounting Screw (center), "M466" (right)
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_move_to(cr, ox + 18.0f, oy + 26.0f);
    cairo_show_text(cr, "WBS");
    cairo_new_path(cr);

    cairo_move_to(cr, ox + w - 54.0f, oy + 26.0f);
    cairo_show_text(cr, "M466");
    cairo_new_path(cr);

    if (channelLabel && channelLabel[0] != '\0') {
        cairo_set_font_size(cr, 8.0);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, ox + w - 52.0f, oy + 38.0f);
        cairo_show_text(cr, channelLabel);
        cairo_new_path(cr);
    }

    // Top Mounting Screw
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, ox + w * 0.5f, oy + 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);

    // Helpers for rendering knobs & buttons
    auto drawRotaryKnob = [&](float kx, float ky, float kr, float norm, const char* label) {
        if (photoReal) {
            cairo_pattern_t* sh = cairo_pattern_create_radial(kx + 1, ky + 2, 2, kx + 1, ky + 2, kr + 4);
            cairo_pattern_add_color_stop_rgba(sh, 0.0, 0.0, 0.0, 0.0, 0.4);
            cairo_pattern_add_color_stop_rgba(sh, 1.0, 0.0, 0.0, 0.0, 0.0);
            cairo_set_source(cr, sh);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx + 1, ky + 2, kr + 4, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(sh);

            cairo_set_source_rgba(cr, 0.10, 0.11, 0.13, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_pattern_t* cap = cairo_pattern_create_linear(kx - kr, ky - kr, kx + kr, ky + kr);
            cairo_pattern_add_color_stop_rgba(cap, 0.0, 0.85, 0.86, 0.88, 1.0);
            cairo_pattern_add_color_stop_rgba(cap, 0.5, 0.65, 0.66, 0.68, 1.0);
            cairo_pattern_add_color_stop_rgba(cap, 1.0, 0.45, 0.46, 0.48, 1.0);
            cairo_set_source(cr, cap);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr * 0.72f, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(cap);

            const double ang = -0.75 * M_PI + norm * 1.5 * M_PI;
            cairo_set_line_width(cr, 2.0);
            cairo_set_source_rgba(cr, 0.95, 0.96, 0.98, 1.0);
            cairo_move_to(cr, kx, ky);
            cairo_line_to(cr, kx + kr * 0.92f * std::cos(ang), ky + kr * 0.92f * std::sin(ang));
            cairo_stroke(cr);
        } else {
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr, 0, 2 * M_PI);
            cairo_stroke(cr);

            const double ang = -0.75 * M_PI + norm * 1.5 * M_PI;
            cairo_move_to(cr, kx, ky);
            cairo_line_to(cr, kx + kr * std::cos(ang), ky + kr * std::sin(ang));
            cairo_stroke(cr);
        }

        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, label, &ext);
        cairo_move_to(cr, kx - ext.width * 0.5f, ky + kr + 13.0f);
        cairo_show_text(cr, label);
        cairo_new_path(cr);
    };

    auto drawRoundButton = [&](float bx, float by, float br, bool isPressed, const char* label, bool hasLed, bool ledLit, const Color& ledColor) {
        if (hasLed) {
            const float ly = by - br - 10.0f;
            if (photoReal) {
                if (ledLit) {
                    cairo_pattern_t* lg = cairo_pattern_create_radial(bx, ly, 0.5, bx, ly, 6.0);
                    cairo_pattern_add_color_stop_rgba(lg, 0.0, 1.0, 0.9, 0.3, 1.0);
                    cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.8, 0.4, 0.0, 0.0);
                    cairo_set_source(cr, lg);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, bx, ly, 6.0, 0, 2 * M_PI);
                    cairo_fill(cr);
                    cairo_pattern_destroy(lg);

                    setColor(cr, ledColor);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, bx, ly, 3.0, 0, 2 * M_PI);
                    cairo_fill(cr);
                } else {
                    cairo_set_source_rgba(cr, 0.25, 0.26, 0.28, 0.8);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, bx, ly, 3.0, 0, 2 * M_PI);
                    cairo_fill(cr);
                }
            } else {
                cairo_set_line_width(cr, 1.0);
                cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
                cairo_new_sub_path(cr);
                cairo_arc(cr, bx, ly, 3.0, 0, 2 * M_PI);
                if (ledLit) cairo_fill(cr);
                else cairo_stroke(cr);
            }
        }

        if (photoReal) {
            cairo_set_source_rgba(cr, 0.12, 0.13, 0.15, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br + 2.0f, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_set_source_rgba(cr, isPressed ? 0.30 : 0.85, isPressed ? 0.32 : 0.86, isPressed ? 0.35 : 0.88, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.25, 0.26, 0.28, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br, 0, 2 * M_PI);
            cairo_stroke(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br, 0, 2 * M_PI);
            if (isPressed) cairo_fill(cr);
            else cairo_stroke(cr);
        }

        cairo_set_font_size(cr, 9.0);
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, label, &ext);
        cairo_move_to(cr, bx - br - 8.0f - ext.width, by + ext.height * 0.35f);
        cairo_show_text(cr, label);
        cairo_new_path(cr);
    };

    const float x1 = ox + 48.0f;

    // LED 12
    const float led12X = x1;
    const float led12Y = oy + 68.0f;
    cairo_set_font_size(cr, 9.0);
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_move_to(cr, led12X - 22.0f, led12Y + 3.5f);
    cairo_show_text(cr, "12");
    cairo_new_path(cr);

    if (photoReal) {
        if (led12) {
            cairo_pattern_t* lg = cairo_pattern_create_radial(led12X, led12Y, 0.5, led12X, led12Y, 7.0);
            cairo_pattern_add_color_stop_rgba(lg, 0.0, 1.0, 0.3, 0.2, 1.0);
            cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.8, 0.1, 0.0, 0.0);
            cairo_set_source(cr, lg);
            cairo_new_sub_path(cr);
            cairo_arc(cr, led12X, led12Y, 7.0, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(lg);

            cairo_set_source_rgba(cr, 1.0, 0.3, 0.2, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, led12X, led12Y, 4.0, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_source_rgba(cr, 0.35, 0.36, 0.38, 0.7);
            cairo_new_sub_path(cr);
            cairo_arc(cr, led12X, led12Y, 4.0, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, led12X, led12Y, 4.0, 0, 2 * M_PI);
        if (led12) cairo_fill(cr);
        else cairo_stroke(cr);
    }

    // LIMIT label
    cairo_set_font_size(cr, 8.0);
    cairo_text_extents_t limitExt;
    cairo_text_extents(cr, "LIMIT", &limitExt);
    cairo_move_to(cr, x1 - limitExt.width * 0.5f, oy + 85.0f);
    cairo_show_text(cr, "LIMIT");
    cairo_new_path(cr);

    // LED 6
    const float led6Y = oy + 100.0f;
    cairo_set_font_size(cr, 9.0);
    cairo_move_to(cr, x1 - 18.0f, led6Y + 3.5f);
    cairo_show_text(cr, "6");
    cairo_new_path(cr);

    if (photoReal) {
        if (led6) {
            cairo_pattern_t* lg = cairo_pattern_create_radial(x1, led6Y, 0.5, x1, led6Y, 7.0);
            cairo_pattern_add_color_stop_rgba(lg, 0.0, 0.4, 1.0, 0.4, 1.0);
            cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.0, 0.8, 0.2, 0.0);
            cairo_set_source(cr, lg);
            cairo_new_sub_path(cr);
            cairo_arc(cr, x1, led6Y, 7.0, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(lg);

            setColor(cr, Palette::LedGreen);
            cairo_new_sub_path(cr);
            cairo_arc(cr, x1, led6Y, 4.0, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_source_rgba(cr, 0.35, 0.36, 0.38, 0.7);
            cairo_new_sub_path(cr);
            cairo_arc(cr, x1, led6Y, 4.0, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, x1, led6Y, 4.0, 0, 2 * M_PI);
        if (led6) cairo_fill(cr);
        else cairo_stroke(cr);
    }

    // Knobs & Buttons Left Column
    const float normLimThld = std::clamp(limThld / 20.0f, 0.0f, 1.0f);
    drawRotaryKnob(x1, oy + 155.0f, 18.0f, normLimThld, "LIMIT THLD");
    drawRoundButton(x1, oy + 236.0f, 10.0f, limIn, "LIM", true, limIn, Palette::LedGreen);
    drawRoundButton(x1, oy + 296.0f, 10.0f, dsIn, "DS", false, false, Palette::LedGreen);
    drawRoundButton(x1, oy + 352.0f, 10.0f, grVuMode, "GR", false, false, Palette::LedGreen);
    cairo_set_font_size(cr, 8.0);
    cairo_move_to(cr, x1 + 14.0f, oy + 356.0f);
    cairo_show_text(cr, "VU");
    cairo_new_path(cr);

    const float normCompThld = std::clamp((compThld + 20.0f) / 20.0f, 0.0f, 1.0f);
    drawRotaryKnob(x1, oy + 432.0f, 18.0f, normCompThld, "COMP THLD");
    drawRoundButton(x1, oy + 512.0f, 10.0f, compIn, "COMP", true, compIn, Palette::LedAmber);
    drawRoundButton(x1, oy + 574.0f, 10.0f, insIn, "INS", false, false, Palette::LedGreen);

    // Right Column
    const float x2 = ox + 126.0f;
    const float normSens = std::clamp((sensDb + 10.0f) / 18.0f, 0.0f, 1.0f);
    drawRotaryKnob(x2, oy + 104.0f, 18.0f, normSens, "SENS");

    const float normLimRls = std::clamp((limRls - 0.1f) / 4.9f, 0.0f, 1.0f);
    drawRotaryKnob(x2, oy + 208.0f, 18.0f, normLimRls, "RLS");

    const float normDsFreq = std::clamp((dsFreq - 1000.0f) / 5000.0f, 0.0f, 1.0f);
    drawRotaryKnob(x2, oy + 318.0f, 23.0f, normDsFreq, "DS - MG");
    cairo_set_font_size(cr, 7.5);
    cairo_set_source_rgba(cr, 0.2, 0.2, 0.22, 1.0);
    cairo_move_to(cr, x2 - 32.0f, oy + 348.0f);
    cairo_show_text(cr, "1kHz");
    cairo_new_path(cr);
    cairo_move_to(cr, x2 + 12.0f, oy + 348.0f);
    cairo_show_text(cr, "6kHz");
    cairo_new_path(cr);

    const float normSlope = std::clamp((compSlope - 1.5f) / 3.5f, 0.0f, 1.0f);
    drawRotaryKnob(x2, oy + 432.0f, 18.0f, normSlope, "SLOPE");

    const float normCompRls = std::clamp((compRls - 0.2f) / 4.8f, 0.0f, 1.0f);
    drawRotaryKnob(x2, oy + 532.0f, 18.0f, normCompRls, "RLS");

    // Bottom Silkscreen & Screw
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_set_source_rgba(cr, 0.12, 0.14, 0.16, 1.0);
    cairo_text_extents_t botExt;
    cairo_text_extents(cr, "LIMITER - COMPRESSOR", &botExt);
    cairo_move_to(cr, ox + (w - botExt.width) * 0.5f, oy + h - 45.0f);
    cairo_show_text(cr, "LIMITER - COMPRESSOR");
    cairo_new_path(cr);

    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, ox + w * 0.5f, oy + h - 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);
}

void SharedGraphicsCore::drawM466MPanel(
    cairo_t* cr,
    float ox,
    float oy,
    float w,
    float h,
    float needleDb,
    bool isVuMode,
    bool hasTwoM466,
    bool isLinked,
    int compTieBus,
    int meterSource,
    const PluginGuiModel* model,
    AestheticTheme theme)
{
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Chassis Body
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.92, 0.93, 0.94, 1.0);
        cairo_rectangle(cr, ox, oy, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.15, 0.16, 0.18, 1.0);
        cairo_rectangle(cr, ox + 1.0f, oy + 1.0f, w - 2.0f, h - 2.0f);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, ox, oy, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, ox + 2.0f, oy + 2.0f, w - 4.0f, h - 4.0f);
        cairo_stroke(cr);
    }

    // Top Header: "WBS", screw, "M466M"
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_move_to(cr, ox + 18.0f, oy + 26.0f);
    cairo_show_text(cr, "WBS");
    cairo_new_path(cr);

    cairo_move_to(cr, ox + w - 58.0f, oy + 26.0f);
    cairo_show_text(cr, "M466M");
    cairo_new_path(cr);

    cairo_set_font_size(cr, 7.5);
    setColor(cr, Palette::TextGold);
    cairo_text_extents_t subExt;
    cairo_text_extents(cr, "COMPRESSOR METER", &subExt);
    cairo_move_to(cr, ox + (w - subExt.width) * 0.5f, oy + 42.0f);
    cairo_show_text(cr, "COMPRESSOR METER");
    cairo_new_path(cr);

    // Top Mounting Screw
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, ox + w * 0.5f, oy + 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);

    // 2. THE VERTICAL EDGEWISE METER ("THE NEEDLE THAT FALLS")
    const float mx = ox + 26.0f;
    const float my = oy + 56.0f;
    const float mw = 124.0f;
    const float mh = 340.0f;

    if (photoReal) {
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_rectangle(cr, mx - 2.0f, my - 2.0f, mw + 4.0f, mh + 4.0f);
        cairo_fill(cr);

        cairo_pattern_t* lamp = cairo_pattern_create_linear(mx, my, mx, my + mh);
        cairo_pattern_add_color_stop_rgba(lamp, 0.0, 0.99, 0.95, 0.82, 1.0);
        cairo_pattern_add_color_stop_rgba(lamp, 0.5, 0.98, 0.90, 0.70, 1.0);
        cairo_pattern_add_color_stop_rgba(lamp, 1.0, 0.92, 0.80, 0.55, 1.0);
        cairo_set_source(cr, lamp);
        cairo_rectangle(cr, mx, my, mw, mh);
        cairo_fill(cr);
        cairo_pattern_destroy(lamp);

        cairo_set_source_rgba(cr, 0.92, 0.22, 0.18, 0.40);
        cairo_rectangle(cr, mx + 1.0f, my + 1.0f, mw - 2.0f, 42.0f);
        cairo_fill(cr);
    } else {
        cairo_set_source_rgba(cr, 0.98, 0.98, 0.98, 1.0);
        cairo_rectangle(cr, mx, my, mw, mh);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_rectangle(cr, mx, my, mw, mh);
        cairo_stroke(cr);
    }

    const struct ScaleMark {
        const char* label;
        float norm;
        bool isRed;
    } marks[] = {
        { "+3", 0.98f, true },
        { "+2", 0.94f, true },
        { "+1", 0.90f, true },
        { "0",  0.86f, false },
        { "-1", 0.80f, false },
        { "-2", 0.74f, false },
        { "-3", 0.68f, false },
        { "-5", 0.58f, false },
        { "-7", 0.48f, false },
        { "-10", 0.38f, false },
        { "-15", 0.26f, false },
        { "-20", 0.14f, false },
        { "-∞", 0.03f, false }
    };

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    for (const auto& sm : marks) {
        const float ty = my + mh - 8.0f - sm.norm * (mh - 16.0f);

        cairo_set_line_width(cr, sm.label[0] == '0' ? 1.6 : 1.0);
        if (sm.isRed) cairo_set_source_rgba(cr, 0.85, 0.15, 0.12, 1.0);
        else cairo_set_source_rgba(cr, 0.15, 0.16, 0.18, 0.9);
        cairo_move_to(cr, mx + 2.0f, ty);
        cairo_line_to(cr, mx + 12.0f, ty);
        cairo_stroke(cr);

        cairo_set_font_size(cr, 7.5);
        cairo_move_to(cr, mx + 15.0f, ty + 2.5f);
        cairo_show_text(cr, sm.label);
        cairo_new_path(cr);

        cairo_move_to(cr, mx + mw - 12.0f, ty);
        cairo_line_to(cr, mx + mw - 2.0f, ty);
        cairo_stroke(cr);
    }

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_set_source_rgba(cr, 0.25, 0.26, 0.30, 0.85);
    cairo_text_extents_t grExt;
    cairo_text_extents(cr, "GAIN REDUCTION", &grExt);
    cairo_move_to(cr, mx + (mw - grExt.width) * 0.5f, my + 140.0f);
    cairo_show_text(cr, "GAIN REDUCTION");
    cairo_new_path(cr);

    cairo_set_font_size(cr, 11.0);
    cairo_text_extents_t vuExt;
    cairo_text_extents(cr, "VU", &vuExt);
    cairo_move_to(cr, mx + (mw - vuExt.width) * 0.5f, my + 220.0f);
    cairo_show_text(cr, "VU");
    cairo_new_path(cr);

    // MOVING NEEDLE ("THE NEEDLE THAT FALLS")
    float ny = my + mh - 8.0f - 0.86f * (mh - 16.0f);
    if (!isVuMode) {
        const float grClamp = std::clamp(needleDb, 0.0f, 30.0f);
        const float grNorm = std::clamp(0.86f - (grClamp / 30.0f) * 0.82f, 0.04f, 0.86f);
        ny = my + mh - 8.0f - grNorm * (mh - 16.0f);
    } else {
        const float vuNorm = std::clamp((needleDb + 20.0f) / 23.0f, 0.04f, 0.98f);
        ny = my + mh - 8.0f - vuNorm * (mh - 16.0f);
    }

    if (photoReal) {
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.35);
        cairo_move_to(cr, mx + 4.0f, ny + 2.0f);
        cairo_line_to(cr, mx + mw - 4.0f, ny + 2.0f);
        cairo_stroke(cr);
    }

    cairo_set_line_width(cr, 2.0);
    cairo_set_source_rgba(cr, 0.10, 0.11, 0.14, 1.0);
    cairo_move_to(cr, mx + 3.0f, ny);
    cairo_line_to(cr, mx + mw - 3.0f, ny);
    cairo_stroke(cr);

    cairo_set_source_rgba(cr, 0.88, 0.15, 0.12, 1.0);
    cairo_rectangle(cr, mx + mw * 0.5f - 7.0f, ny - 3.5f, 14.0f, 7.0f);
    cairo_fill(cr);

    // 3. CONTROLS BELOW METER
    // A. [ ● STEREO LINK ] Button (PRESENT ONLY IF hasTwoM466 == true!)
    if (hasTwoM466) {
        const float linkX = ox + 28.0f;
        const float linkY = oy + 414.0f;
        const float linkW = 120.0f;
        const float linkH = 34.0f;

        if (photoReal) {
            cairo_set_source_rgba(cr, isLinked ? 0.22 : 0.10, isLinked ? 0.18 : 0.11, isLinked ? 0.08 : 0.13, 1.0);
            cairo_rectangle(cr, linkX, linkY, linkW, linkH);
            cairo_fill(cr);

            cairo_set_line_width(cr, isLinked ? 1.6 : 1.0);
            setColor(cr, isLinked ? Palette::TextGold : Palette::TextDim);
            cairo_rectangle(cr, linkX, linkY, linkW, linkH);
            cairo_stroke(cr);

            const float ledX = linkX + 16.0f;
            const float ledY = linkY + linkH * 0.5f;
            if (isLinked) {
                cairo_pattern_t* lg = cairo_pattern_create_radial(ledX, ledY, 0.5, ledX, ledY, 8.0);
                cairo_pattern_add_color_stop_rgba(lg, 0.0, 1.0, 0.85, 0.35, 1.0);
                cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.85, 0.60, 0.0, 0.0);
                cairo_set_source(cr, lg);
                cairo_new_sub_path(cr);
                cairo_arc(cr, ledX, ledY, 8.0, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(lg);

                setColor(cr, Palette::TextGold);
                cairo_new_sub_path(cr);
                cairo_arc(cr, ledX, ledY, 4.0, 0, 2 * M_PI);
                cairo_fill(cr);
            } else {
                cairo_set_source_rgba(cr, 0.28, 0.29, 0.32, 0.8);
                cairo_new_sub_path(cr);
                cairo_arc(cr, ledX, ledY, 3.5, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        } else {
            cairo_set_source_rgba(cr, isLinked ? 0.88 : 0.98, isLinked ? 0.88 : 0.98, isLinked ? 0.88 : 0.98, 1.0);
            cairo_rectangle(cr, linkX, linkY, linkW, linkH);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_rectangle(cr, linkX, linkY, linkW, linkH);
            cairo_stroke(cr);
        }

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.5);
        setColor(cr, isLinked ? Palette::TextGold : (photoReal ? Palette::TextWhite : Palette::TextDark));
        cairo_move_to(cr, linkX + 32.0f, linkY + linkH * 0.5f + 3.5f);
        cairo_show_text(cr, isLinked ? "STEREO LINK ON" : "STEREO LINK");
        cairo_new_path(cr);
    }

    // B. COMP TIE Bus Pushbuttons
    const float tieHeaderY = oy + 466.0f;
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.0);
    cairo_set_source_rgba(cr, 0.2, 0.22, 0.25, 1.0);
    cairo_text_extents_t tieExt;
    cairo_text_extents(cr, "COMP TIE BUS", &tieExt);
    cairo_move_to(cr, ox + (w - tieExt.width) * 0.5f, tieHeaderY);
    cairo_show_text(cr, "COMP TIE BUS");
    cairo_new_path(cr);

    const char* busNames[] = { "BUS A", "BUS B", "OFF" };
    for (int b = 0; b < 3; ++b) {
        const float bx = ox + 16.0f + b * 50.0f;
        const float by = tieHeaderY + 8.0f;
        const float bw = 44.0f;
        const float bh = 24.0f;
        const bool isSelected = (compTieBus == (b == 2 ? 0 : b + 1));

        if (photoReal) {
            cairo_set_source_rgba(cr, isSelected ? 0.25 : 0.10, isSelected ? 0.20 : 0.11, isSelected ? 0.10 : 0.13, 1.0);
            cairo_rectangle(cr, bx, by, bw, bh);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            setColor(cr, isSelected ? Palette::TextGold : Palette::TextDim);
            cairo_rectangle(cr, bx, by, bw, bh);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 8.0);
            setColor(cr, isSelected ? Palette::TextGold : Palette::TextWhite);
        } else {
            cairo_set_source_rgba(cr, isSelected ? 0.85 : 0.98, isSelected ? 0.85 : 0.98, isSelected ? 0.85 : 0.98, 1.0);
            cairo_rectangle(cr, bx, by, bw, bh);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_rectangle(cr, bx, by, bw, bh);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 8.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_text_extents_t bExt;
        cairo_text_extents(cr, busNames[b], &bExt);
        cairo_move_to(cr, bx + (bw - bExt.width) * 0.5f, by + bh * 0.5f + bExt.height * 0.4f);
        cairo_show_text(cr, busNames[b]);
        cairo_new_path(cr);
    }

    // C. METER SOURCE Selector
    const float srcHeaderY = oy + 524.0f;
    cairo_set_font_size(cr, 8.0);
    cairo_set_source_rgba(cr, 0.2, 0.22, 0.25, 1.0);
    cairo_text_extents_t srcExt;
    cairo_text_extents(cr, "METER SOURCE", &srcExt);
    cairo_move_to(cr, ox + (w - srcExt.width) * 0.5f, srcHeaderY);
    cairo_show_text(cr, "METER SOURCE");
    cairo_new_path(cr);

    const char* srcNames[] = { "CH 1", "CH 2", "BUS" };
    for (int s = 0; s < 3; ++s) {
        const float sx = ox + 22.0f + s * 45.0f;
        const float sy = srcHeaderY + 8.0f;
        const float sw = 42.0f;
        const float sh = 22.0f;
        const bool isSelected = (meterSource == s);

        if (photoReal) {
            cairo_set_source_rgba(cr, isSelected ? 0.22 : 0.10, isSelected ? 0.18 : 0.11, isSelected ? 0.08 : 0.13, 1.0);
            cairo_rectangle(cr, sx, sy, sw, sh);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            setColor(cr, isSelected ? Palette::TextGold : Palette::TextDim);
            cairo_rectangle(cr, sx, sy, sw, sh);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 7.5);
            setColor(cr, isSelected ? Palette::TextGold : Palette::TextWhite);
        } else {
            cairo_set_source_rgba(cr, isSelected ? 0.85 : 0.98, isSelected ? 0.85 : 0.98, isSelected ? 0.85 : 0.98, 1.0);
            cairo_rectangle(cr, sx, sy, sw, sh);
            cairo_fill(cr);
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_rectangle(cr, sx, sy, sw, sh);
            cairo_stroke(cr);
            cairo_set_font_size(cr, 7.5);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_text_extents_t sExt;
        cairo_text_extents(cr, srcNames[s], &sExt);
        cairo_move_to(cr, sx + (sw - sExt.width) * 0.5f, sy + sh * 0.5f + sExt.height * 0.4f);
        cairo_show_text(cr, srcNames[s]);
        cairo_new_path(cr);
    }

    // D. ZERO CAL Trimmer Potentiometer
    const float calX = ox + w * 0.5f;
    const float calY = oy + 586.0f;
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.18, 0.19, 0.22, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, calX, calY, 12.0f, 0, 2 * M_PI);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.35, 0.36, 0.40, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, calX, calY, 12.0f, 0, 2 * M_PI);
        cairo_stroke(cr);

        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.80, 0.82, 0.85, 1.0);
        cairo_move_to(cr, calX - 7.0f, calY);
        cairo_line_to(cr, calX + 7.0f, calY);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, calX, calY, 10.0f, 0, 2 * M_PI);
        cairo_stroke(cr);
        cairo_move_to(cr, calX - 6.0f, calY);
        cairo_line_to(cr, calX + 6.0f, calY);
        cairo_stroke(cr);
    }
    cairo_set_font_size(cr, 7.5);
    cairo_set_source_rgba(cr, 0.2, 0.22, 0.25, 1.0);
    cairo_text_extents_t calExt;
    cairo_text_extents(cr, "ZERO CAL", &calExt);
    cairo_move_to(cr, calX - calExt.width * 0.5f, calY + 22.0f);
    cairo_show_text(cr, "ZERO CAL");
    cairo_new_path(cr);

    // E. Pairing Toggle Pill [ 1x M466 | 2x M466 ]
    const float pairX = ox + 22.0f;
    const float pairY = oy + 648.0f;
    const float pairW = 132.0f;
    const float pairH = 22.0f;

    if (photoReal) {
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 0.95);
        cairo_rectangle(cr, pairX, pairY, pairW, pairH);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.32, 0.34, 0.38, 0.8);
        cairo_rectangle(cr, pairX, pairY, pairW, pairH);
        cairo_stroke(cr);

        const float halfW = pairW * 0.5f;
        const float activeX = hasTwoM466 ? (pairX + halfW) : pairX;
        cairo_set_source_rgba(cr, 0.24, 0.19, 0.08, 0.98);
        cairo_rectangle(cr, activeX, pairY, halfW, pairH);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.2);
        setColor(cr, Palette::TextGold);
        cairo_rectangle(cr, activeX, pairY, halfW, pairH);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 0.95, 0.95, 0.95, 1.0);
        cairo_rectangle(cr, pairX, pairY, pairW, pairH);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
        cairo_rectangle(cr, pairX, pairY, pairW, pairH);
        cairo_stroke(cr);
    }

    cairo_set_font_size(cr, 7.5);
    setColor(cr, !hasTwoM466 ? Palette::TextGold : Palette::TextDim);
    cairo_move_to(cr, pairX + 8.0f, pairY + 14.5f);
    cairo_show_text(cr, "1x M466");
    cairo_new_path(cr);

    setColor(cr, hasTwoM466 ? Palette::TextGold : Palette::TextDim);
    cairo_move_to(cr, pairX + pairW * 0.5f + 8.0f, pairY + 14.5f);
    cairo_show_text(cr, "2x M466");
    cairo_new_path(cr);

    // Bottom Silkscreen & Screw
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_set_source_rgba(cr, 0.12, 0.14, 0.16, 1.0);
    cairo_text_extents_t botExt;
    cairo_text_extents(cr, "METER MODULE", &botExt);
    cairo_move_to(cr, ox + (w - botExt.width) * 0.5f, oy + h - 45.0f);
    cairo_show_text(cr, "METER MODULE");
    cairo_new_path(cr);

    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, ox + w * 0.5f, oy + h - 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);
}

void SharedGraphicsCore::drawM466Panel(
    cairo_t* cr,
    float w,
    float h,
    float limThld,
    float sensDb,
    float limRls,
    float dsFreq,
    float compThld,
    float compSlope,
    float compRls,
    bool limIn,
    bool dsIn,
    bool grVuMode,
    bool compIn,
    bool insIn,
    bool led6,
    bool led12,
    float grDb,
    AestheticTheme theme,
    const PluginGuiModel* model)
{
    const int channelCount = (model ? model->m466ChannelCount : 2);
    const bool isLinked = (model ? model->m466StereoLinked : true);
    const int compTieBus = (model ? model->m466CompTieBus : 1);
    const int meterSource = (model ? model->m466MeterSource : 0);
    const bool isVu = (model ? model->m466IsVuMode : grVuMode);

    if (channelCount == 1) {
        // 1x M466 (Mono): [ M466 Ch 1 ] [ M466M ] -> Width = 352
        drawM466Strip(cr, 0.0f, 0.0f, 176.0f, h, "CH 1",
                      limThld, sensDb, limRls, dsFreq, compThld, compSlope, compRls,
                      limIn, dsIn, grVuMode, compIn, insIn, led6, led12, theme);

        drawM466MPanel(cr, 176.0f, 0.0f, 176.0f, h,
                       grDb, isVu, false /* hasTwoM466 = false -> NO LINK BUTTON */,
                       isLinked, compTieBus, meterSource, model, theme);
    } else {
        // 2x M466 (Stereo Pair): [ M466 Ch 1 ] [ M466M ] [ M466 Ch 2 ] -> Width = 528
        drawM466Strip(cr, 0.0f, 0.0f, 176.0f, h, "CH 1",
                      limThld, sensDb, limRls, dsFreq, compThld, compSlope, compRls,
                      limIn, dsIn, grVuMode, compIn, insIn, led6, led12, theme);

        drawM466MPanel(cr, 176.0f, 0.0f, 176.0f, h,
                       grDb, isVu, true /* hasTwoM466 = true -> STEREO LINK BUTTON IS ADDED! */,
                       isLinked, compTieBus, meterSource, model, theme);

        drawM466Strip(cr, 352.0f, 0.0f, 176.0f, h, "CH 2",
                      limThld, sensDb, limRls, dsFreq, compThld, compSlope, compRls,
                      limIn, dsIn, grVuMode, compIn, insIn, led6, led12, theme);
    }

    if (model) {
        drawThemeToggle(cr, model->themeToggleRect, theme);
        drawWebRemoteBadge(cr, model->webRemoteRect, theme, model->modelCode);
    }
}

void SharedGraphicsCore::drawM468Panel(
    cairo_t* cr,
    float w,
    float h,
    float dsFreq,
    float thresholdDb,
    float depthDb,
    float filterQ,
    float releaseSec,
    bool dsIn,
    bool listenMode,
    bool isSplitBand,
    bool insIn,
    bool sDetect,
    float grDb,
    AestheticTheme theme)
{
    // =========================================================================
    // WARD-BECK SYSTEMS M468 DE-ESSER / ANTI-SIBILANCE CONTROLLER
    // =========================================================================
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Chassis
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.92, 0.93, 0.94, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.15, 0.16, 0.18, 1.0);
        cairo_rectangle(cr, 1.0f, 1.0f, w - 2.0f, h - 2.0f);
        cairo_stroke(cr);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 2, 2, w - 4, h - 4);
        cairo_stroke(cr);
    }

    // Top Header: "WBS", screw, "M468"
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_move_to(cr, 18.0f, 26.0f);
    cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

    cairo_move_to(cr, w - 54.0f, 26.0f);
    cairo_show_text(cr, "M468");
        cairo_new_path(cr);

    // Top Mounting Screw
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, w * 0.5f, 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);

    // Subtitle
    cairo_set_font_size(cr, 8.5);
    cairo_move_to(cr, 32.0f, 44.0f);
    cairo_show_text(cr, "DE-ESSER / SIBILANCE");
        cairo_new_path(cr);

    // Sibilance Reduction & S-DETECT 5-LED Ladder (Y: 60 to 110)
    const float ledBaseX = w * 0.5f - 40.0f;
    const float ledStepX = 20.0f;
    const char* ledLbls[] = { "-2", "-4", "-8", "-12", "S-DET" };
    const float ledThreshs[] = { 2.0f, 4.0f, 8.0f, 12.0f, 1.5f };

    for (int i = 0; i < 5; ++i) {
        const float lx = ledBaseX + i * ledStepX;
        const float ly = 75.0f;
        const bool isLit = (i == 4) ? sDetect : (grDb >= ledThreshs[i]);

        // Label above
        cairo_set_font_size(cr, 7.0);
        cairo_set_source_rgba(cr, 0.15, 0.16, 0.18, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, ledLbls[i], &ext);
        cairo_move_to(cr, lx - ext.width * 0.5f, ly - 7.0f);
        cairo_show_text(cr, ledLbls[i]);
        cairo_new_path(cr);

        if (photoReal) {
            if (isLit) {
                cairo_pattern_t* lg = cairo_pattern_create_radial(lx, ly, 0.5, lx, ly, 6.0);
                lg = cairo_pattern_create_radial(lx, ly, 0.5, lx, ly, 6.0);
                if (i == 4) {
                    cairo_pattern_add_color_stop_rgba(lg, 0.0, 1.0, 0.2, 0.2, 1.0);
                    cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.9, 0.0, 0.0, 0.0);
                } else {
                    cairo_pattern_add_color_stop_rgba(lg, 0.0, 1.0, 0.85, 0.2, 1.0);
                    cairo_pattern_add_color_stop_rgba(lg, 1.0, 0.8, 0.5, 0.0, 0.0);
                }
                cairo_set_source(cr, lg);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 6.0, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(lg);

                setColor(cr, (i == 4) ? Palette::LedRed : Palette::LedAmber);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 3.5, 0, 2 * M_PI);
                cairo_fill(cr);
            } else {
                cairo_set_source_rgba(cr, 0.35, 0.36, 0.38, 0.7);
                cairo_new_sub_path(cr);
                cairo_arc(cr, lx, ly, 3.5, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 3.5, 0, 2 * M_PI);
            if (isLit) cairo_fill(cr);
            else cairo_stroke(cr);
        }
    }

    auto drawKnobM468 = [&](float kx, float ky, float kr, float norm, const char* label, const char* valStr) {
        if (photoReal) {
            cairo_set_source_rgba(cr, 0.10, 0.11, 0.13, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_pattern_t* cap = cairo_pattern_create_linear(kx - kr, ky - kr, kx + kr, ky + kr);
            cairo_pattern_add_color_stop_rgba(cap, 0.0, 0.85, 0.86, 0.88, 1.0);
            cairo_pattern_add_color_stop_rgba(cap, 0.5, 0.65, 0.66, 0.68, 1.0);
            cairo_pattern_add_color_stop_rgba(cap, 1.0, 0.45, 0.46, 0.48, 1.0);
            cairo_set_source(cr, cap);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr * 0.72f, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(cap);

            const double ang = -0.75 * M_PI + norm * 1.5 * M_PI;
            cairo_set_line_width(cr, 2.0);
            cairo_set_source_rgba(cr, 0.95, 0.96, 0.98, 1.0);
            cairo_move_to(cr, kx, ky);
            cairo_line_to(cr, kx + kr * 0.92f * std::cos(ang), ky + kr * 0.92f * std::sin(ang));
            cairo_stroke(cr);
        } else {
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, kx, ky, kr, 0, 2 * M_PI);
            cairo_stroke(cr);

            const double ang = -0.75 * M_PI + norm * 1.5 * M_PI;
            cairo_move_to(cr, kx, ky);
            cairo_line_to(cr, kx + kr * std::cos(ang), ky + kr * std::sin(ang));
            cairo_stroke(cr);
        }

        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, label, &ext);
        cairo_move_to(cr, kx - ext.width * 0.5f, ky + kr + 12.0f);
        cairo_show_text(cr, label);
        cairo_new_path(cr);

        if (valStr) {
            cairo_set_font_size(cr, 7.5);
            cairo_set_source_rgba(cr, 0.35, 0.36, 0.38, 1.0);
            cairo_text_extents_t vext;
            cairo_text_extents(cr, valStr, &vext);
            cairo_move_to(cr, kx - vext.width * 0.5f, ky + kr + 22.0f);
            cairo_show_text(cr, valStr);
        cairo_new_path(cr);
        }
    };

    const float x1 = 48.0f;
    const float x2 = 126.0f;

    // 1. DS FREQ Knob (Left, 1 kHz to 10 kHz)
    const float normFreq = std::clamp((dsFreq - 1000.0f) / 9000.0f, 0.0f, 1.0f);
    char fStr[16]; std::snprintf(fStr, sizeof(fStr), "%.1f kHz", dsFreq / 1000.0f);
    drawKnobM468(x1, 170.0f, 20.0f, normFreq, "DS FREQ", fStr);

    // 2. Q / WIDTH Knob (Right, 0.7 to 4.0)
    const float normQ = std::clamp((filterQ - 0.7f) / 3.3f, 0.0f, 1.0f);
    drawKnobM468(x2, 170.0f, 18.0f, normQ, "Q / WIDTH", "BAND");

    // 3. Buttons: DS IN and LISTEN
    auto drawBtnM468 = [&](float bx, float by, float br, bool isPressed, const char* label, bool lit, const Color& col) {
        if (photoReal) {
            cairo_set_source_rgba(cr, 0.12, 0.13, 0.15, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br + 2.0f, 0, 2 * M_PI);
            cairo_fill(cr);

            cairo_set_source_rgba(cr, isPressed ? 0.30 : 0.85, isPressed ? 0.32 : 0.86, isPressed ? 0.35 : 0.88, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, by, br, 0, 2 * M_PI);
            if (isPressed) cairo_fill(cr);
            else cairo_stroke(cr);
        }

        // Tally LED above
        const float ly = by - br - 8.0f;
        if (photoReal) {
            setColor(cr, lit ? col : Palette::TextDim);
            cairo_new_sub_path(cr);
            cairo_arc(cr, bx, ly, 3.0, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        cairo_set_font_size(cr, 8.5);
        cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
        cairo_text_extents_t ext;
        cairo_text_extents(cr, label, &ext);
        cairo_move_to(cr, bx - ext.width * 0.5f, by + br + 12.0f);
        cairo_show_text(cr, label);
        cairo_new_path(cr);
    };

    drawBtnM468(x1, 265.0f, 10.0f, dsIn, "DS IN", dsIn, Palette::LedGreen);
    drawBtnM468(x2, 265.0f, 10.0f, listenMode, "LISTEN", listenMode, Palette::LedAmber);

    // 4. THRESHOLD Knob (Left, -30 to +10 dB)
    const float normThld = std::clamp((thresholdDb + 30.0f) / 40.0f, 0.0f, 1.0f);
    char thStr[16]; std::snprintf(thStr, sizeof(thStr), "%.0f dB", thresholdDb);
    drawKnobM468(x1, 370.0f, 18.0f, normThld, "THRESH", thStr);

    // 5. DEPTH Knob (Right, 0 to 20 dB)
    const float normDepth = std::clamp(depthDb / 20.0f, 0.0f, 1.0f);
    char dpStr[16]; std::snprintf(dpStr, sizeof(dpStr), "%.0f dB", depthDb);
    drawKnobM468(x2, 370.0f, 18.0f, normDepth, "DEPTH", dpStr);

    // 6. RLS Knob (Right, 20ms to 250ms)
    const float normRls = std::clamp((releaseSec - 0.02f) / 0.23f, 0.0f, 1.0f);
    drawKnobM468(x2, 475.0f, 18.0f, normRls, "RELEASE", "FAST");

    // 7. Buttons: SPLIT and INS
    drawBtnM468(x1, 475.0f, 10.0f, isSplitBand, isSplitBand ? "SPLIT" : "WIDE", isSplitBand, Palette::LedGreen);
    drawBtnM468(x1, 565.0f, 10.0f, insIn, "INS", insIn, Palette::LedAmber);

    // Bottom Silkscreen
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    cairo_set_source_rgba(cr, 0.12, 0.14, 0.16, 1.0);
    cairo_text_extents_t botExt;
    cairo_text_extents(cr, "ANTI-SIBILANCE CONTROLLER", &botExt);
    cairo_move_to(cr, (w - botExt.width) * 0.5f, h - 45.0f);
    cairo_show_text(cr, "ANTI-SIBILANCE CONTROLLER");
        cairo_new_path(cr);

    // Bottom Mounting Screw
    cairo_set_source_rgba(cr, 0.08, 0.09, 0.11, 1.0);
    cairo_new_sub_path(cr);
    cairo_arc(cr, w * 0.5f, h - 22.0f, 5.0f, 0, 2 * M_PI);
    cairo_fill(cr);
}

void SharedGraphicsCore::drawXtmMatrixPanel(
    cairo_t* cr,
    float w,
    float h,
    xtm_matrix::XtmMatrixState& matrixState,
    const char* title,
    const char* modelCode,
    AestheticTheme theme)
{
    // =========================================================================
    // WARD-BECK SYSTEMS XTM-32 / XTM-64 PRECISION MULTICHANNEL MATRIX METERS
    // =========================================================================
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // Chassis background
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.09, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        // Rack ears
        drawRackEarSlot(cr, 12.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, 12.0f, h - 32.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, 22.0f, 20.0f, 10.0f, true);
        drawRackEarSlot(cr, w - 32.0f, h - 32.0f, 20.0f, 10.0f, true);
    } else {
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, w - 6, h - 6);
        cairo_stroke(cr);
    }

    // Outer green border
    const float bx = 52.0f;
    const float by = 24.0f;
    const float bw = w - 104.0f;
    const float bh = h - 70.0f;
    const float br = 8.0f;

    cairo_new_sub_path(cr);
    cairo_arc(cr, bx + bw - br, by + br, br, -M_PI_2, 0);
    cairo_arc(cr, bx + bw - br, by + bh - br, br, 0, M_PI_2);
    cairo_arc(cr, bx + br, by + bh - br, br, M_PI_2, M_PI);
    cairo_arc(cr, bx + br, by + br, br, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);

    cairo_set_line_width(cr, 1.8);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_stroke(cr);

    // Header Silkscreen
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 11.5);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
    cairo_move_to(cr, 66.0f, 18.0f);
    cairo_show_text(cr, "WARD-BECK SYSTEMS");
        cairo_new_path(cr);

    cairo_move_to(cr, w - 380.0f, 18.0f);
    cairo_show_text(cr, title ? title : "XTM MATRIX PRECISION METER BRIDGE");
        cairo_new_path(cr);

    // Render each draggable, selectable meter unit
    const int dragIdx = matrixState.getDraggingMeterIndex();

    for (const auto& m : matrixState.getMeters()) {
        const float mx = m.x;
        const float my = m.y;
        const float mw = m.width;
        const float mh = m.height;

        if (photoReal) {
            // Drop shadow if dragging
            if (static_cast<int>(m.id) == dragIdx) {
                cairo_pattern_t* sh = cairo_pattern_create_radial(mx + mw * 0.5f, my + mh * 0.5f + 4.0f, mw * 0.3f, mx + mw * 0.5f, my + mh * 0.5f + 4.0f, mw * 0.7f);
                cairo_pattern_add_color_stop_rgba(sh, 0.0, 0.0, 0.0, 0.0, 0.7);
                cairo_pattern_add_color_stop_rgba(sh, 1.0, 0.0, 0.0, 0.0, 0.0);
                cairo_set_source(cr, sh);
                cairo_rectangle(cr, mx - 8, my - 6, mw + 16, mh + 16);
                cairo_fill(cr);
                cairo_pattern_destroy(sh);
            }

            // Meter Bezel
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_fill(cr);

            // Dial Illumination (Golden amber)
            cairo_pattern_t* glow = cairo_pattern_create_radial(mx + mw * 0.5f, my + mh * 0.3f, 2.0, mx + mw * 0.5f, my + mh * 0.3f, mw * 0.65f);
            cairo_pattern_add_color_stop_rgba(glow, 0.0, 1.0, 0.88, 0.48, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 0.65, 0.98, 0.70, 0.18, 1.0);
            cairo_pattern_add_color_stop_rgba(glow, 1.0, 0.85, 0.52, 0.08, 1.0);
            cairo_set_source(cr, glow);
            cairo_rectangle(cr, mx + 2, my + 2, mw - 4, mh - 4);
            cairo_fill(cr);
            cairo_pattern_destroy(glow);

            // Arc
            const float pcx = mx + mw * 0.5f;
            const float pcy = my + mh * 1.15f;
            const float pr = mh * 0.92f;
            const double aStart = -0.68 * M_PI;
            const double aZero  = -0.44 * M_PI;
            const double aEnd   = -0.36 * M_PI;

            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aStart, aZero);
            cairo_stroke(cr);

            cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
            cairo_arc(cr, pcx, pcy, pr, aZero, aEnd);
            cairo_stroke(cr);

            // Needle
            const double needleAngle = aStart + std::clamp(static_cast<double>(m.currentNorm), 0.0, 1.0) * (aEnd - aStart);
            cairo_set_line_width(cr, 1.1);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
            cairo_move_to(cr, pcx, pcy);
            cairo_line_to(cr, pcx + (pr - 2.0f) * std::cos(needleAngle), pcy + (pr - 2.0f) * std::sin(needleAngle));
            cairo_stroke(cr);

            // Label at top
            cairo_set_font_size(cr, 6.5);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.12, 1.0);
            cairo_text_extents_t lblExt;
            cairo_text_extents(cr, m.label.c_str(), &lblExt);
            cairo_move_to(cr, pcx - lblExt.width * 0.5f, my + 10.0f);
            cairo_show_text(cr, m.label.c_str());

            // Source badge at bottom
            std::string srcText;
            if (m.assignedChannels.empty()) srcText = "AUTO";
            else if (m.assignedChannels.size() == 1) srcText = "CH" + std::to_string(m.assignedChannels[0] + 1);
            else srcText = std::to_string(m.assignedChannels.size()) + "xΣ";

            cairo_set_font_size(cr, 5.5);
            cairo_set_source_rgba(cr, 0.18, 0.20, 0.22, 1.0);
            cairo_text_extents_t srcExt;
            cairo_text_extents(cr, srcText.c_str(), &srcExt);
            cairo_move_to(cr, pcx - srcExt.width * 0.5f, my + mh - 4.0f);
            cairo_show_text(cr, srcText.c_str());

            // Selection Border & Drag Handles
            if (m.isSelected) {
                cairo_set_line_width(cr, 2.0);
                cairo_set_source_rgba(cr, 0.20, 0.85, 1.0, 1.0); // Vibrant Cyan Highlight
                cairo_rectangle(cr, mx - 1.0f, my - 1.0f, mw + 2.0f, mh + 2.0f);
                cairo_stroke(cr);

                // Corner grip handles
                cairo_set_source_rgba(cr, 1.0, 0.85, 0.20, 1.0); // Gold Corner Grips
                cairo_rectangle(cr, mx - 3, my - 3, 5, 5);
                cairo_fill(cr);
                cairo_rectangle(cr, mx + mw - 2, my - 3, 5, 5);
                cairo_fill(cr);
                cairo_rectangle(cr, mx - 3, my + mh - 2, 5, 5);
                cairo_fill(cr);
                cairo_rectangle(cr, mx + mw - 2, my + mh - 2, 5, 5);
                cairo_fill(cr);
            }
        } else {
            // CAD Blueprint Mode
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, mx, my, mw, mh);
            cairo_stroke(cr);

            if (m.isSelected) {
                cairo_set_line_width(cr, 2.0);
                cairo_set_source_rgba(cr, 0.85, 0.12, 0.12, 1.0);
                cairo_rectangle(cr, mx - 1.0f, my - 1.0f, mw + 2.0f, mh + 2.0f);
                cairo_stroke(cr);
            }
        }
    }

    // Bottom Control & Selected Meter Inspector Bar (Y: h - 42 to h - 12)
    const float barY = h - 42.0f;
    const float barH = 30.0f;
    cairo_set_source_rgba(cr, 0.04, 0.05, 0.06, 0.95);
    cairo_rectangle(cr, 52.0f, barY, w - 104.0f, barH);
    cairo_fill(cr);

    cairo_set_line_width(cr, 1.0);
    if (photoReal) setColor(cr, Palette::WbsGreen);
    else cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
    cairo_rectangle(cr, 52.0f, barY, w - 104.0f, barH);
    cairo_stroke(cr);

    // Auto-Arrange Grid Button
    const float btnArrX = 60.0f;
    const float btnArrY = barY + 5.0f;
    const float btnArrW = 120.0f;
    const float btnArrH = 20.0f;

    cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 1.0);
    cairo_rectangle(cr, btnArrX, btnArrY, btnArrW, btnArrH);
    cairo_fill(cr);

    cairo_set_line_width(cr, 1.0);
    setColor(cr, Palette::WbsGreen);
    cairo_rectangle(cr, btnArrX, btnArrY, btnArrW, btnArrH);
    cairo_stroke(cr);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 8.5);
    setColor(cr, Palette::TextWhite);
    cairo_move_to(cr, btnArrX + 10.0f, btnArrY + 14.0f);
    cairo_show_text(cr, "AUTO ARRANGE");
        cairo_new_path(cr);

    // Selected Meter Inspector Readout
    const int selIdx = matrixState.getSelectedMeterIndex();
    char inspBuf[256];
    if (selIdx >= 0 && selIdx < static_cast<int>(matrixState.getMeterCount())) {
        const auto& selM = matrixState.getMeters()[selIdx];
        std::string chList;
        for (size_t c = 0; c < selM.assignedChannels.size(); ++c) {
            if (c > 0) chList += "+";
            chList += std::to_string(selM.assignedChannels[c] + 1);
        }
        if (chList.empty()) chList = "None";

        std::snprintf(inspBuf, sizeof(inspBuf),
            "SELECTED: %s  |  INPUT CHANNELS SUMMED: [ %s ]  |  TRIM: %+.1f dB  (DRAG TO MOVE)",
            selM.label.c_str(), chList.c_str(), selM.trimDb);
        setColor(cr, Palette::TextGold);
    } else {
        std::snprintf(inspBuf, sizeof(inspBuf),
            "CLICK ANY METER TO SELECT & ROUTE  ·  CLICK & DRAG TO FREELY REPOSITION ANYWHERE");
        setColor(cr, Palette::TextDim);
    }

    cairo_set_font_size(cr, 9.0);
    cairo_move_to(cr, btnArrX + btnArrW + 20.0f, barY + 19.0f);
    cairo_show_text(cr, inspBuf);
        cairo_new_path(cr);
}

void SharedGraphicsCore::drawCircuitDiagram(
    cairo_t* cr,
    float x,
    float y,
    float w,
    float h,
    const CircuitDiagramModel& diagram,
    float animPulse,
    AestheticTheme theme)
{
    if (diagram.nodes.empty()) return;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        cairo_set_source_rgba(cr, 0.07, 0.08, 0.10, 0.95);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        setColor(cr, Palette::CircuitBorder);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.12, 0.14, 0.18, 1.0);
        cairo_rectangle(cr, x, y, w, 20);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.5);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, x + 6, y + 14);
        cairo_show_text(cr, diagram.circuitTitle.c_str());
    } else {
        cairo_set_source_rgba(cr, 0.98, 0.98, 0.96, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_move_to(cr, x + 6, y + 14);
        cairo_show_text(cr, diagram.circuitTitle.c_str());
    }

    // Wires / Signal Flow Arrows
    cairo_set_line_width(cr, 1.3);
    for (const auto& wire : diagram.wires) {
        const CircuitNode* fromNode = nullptr;
        const CircuitNode* toNode = nullptr;
        for (const auto& node : diagram.nodes) {
            if (node.id == wire.fromId) fromNode = &node;
            if (node.id == wire.toId) toNode = &node;
        }

        if (fromNode && toNode) {
            const float x1 = x + fromNode->box.x + fromNode->box.w;
            const float y1 = y + 22.0f + fromNode->box.y + fromNode->box.h / 2.0f;
            const float x2 = x + toNode->box.x;
            const float y2 = y + 22.0f + toNode->box.y + toNode->box.h / 2.0f;

            setColor(cr, (theme == AestheticTheme::PhotoRealisticHardware) ? Palette::CircuitBorder : Color{0.3, 0.3, 0.3, 1.0});
            cairo_move_to(cr, x1, y1);
            cairo_line_to(cr, x2, y2);
            cairo_stroke(cr);

            const float t = std::fmod(animPulse, 1.0f);
            const float px = x1 + t * (x2 - x1);
            const float py = y1 + t * (y2 - y1);
            setColor(cr, Palette::CircuitHighlight);
            cairo_new_sub_path(cr);
            cairo_arc(cr, px, py, 2.0f, 0, 2 * M_PI);
            cairo_fill(cr);
        }
    }

    // Nodes
    for (const auto& node : diagram.nodes) {
        const float nx = x + node.box.x;
        const float ny = y + 22.0f + node.box.y;
        const float nw = node.box.w;
        const float nh = node.box.h;

        if (theme == AestheticTheme::PhotoRealisticHardware) {
            cairo_pattern_t* bpat = cairo_pattern_create_linear(nx, ny, nx, ny + nh);
            cairo_pattern_add_color_stop_rgba(bpat, 0.0, 0.16, 0.18, 0.22, 1.0);
            cairo_pattern_add_color_stop_rgba(bpat, 1.0, 0.10, 0.11, 0.14, 1.0);
            cairo_set_source(cr, bpat);
            cairo_rectangle(cr, nx, ny, nw, nh);
            cairo_fill(cr);
            cairo_pattern_destroy(bpat);

            cairo_set_line_width(cr, 1.0);
            setColor(cr, node.borderColor);
            cairo_rectangle(cr, nx, ny, nw, nh);
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            cairo_text_extents_t textExt;
            cairo_text_extents(cr, node.title.c_str(), &textExt);
            setColor(cr, Palette::TextWhite);
            cairo_move_to(cr, nx + (nw - textExt.width) / 2.0f, ny + 13.0f);
            cairo_show_text(cr, node.title.c_str());
        } else {
            cairo_set_source_rgba(cr, 0.94, 0.94, 0.92, 1.0);
            cairo_rectangle(cr, nx, ny, nw, nh);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
            cairo_rectangle(cr, nx, ny, nw, nh);
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_text_extents_t textExt;
            cairo_text_extents(cr, node.title.c_str(), &textExt);
            cairo_move_to(cr, nx + (nw - textExt.width) / 2.0f, ny + 13.0f);
            cairo_show_text(cr, node.title.c_str());
        }
    }
}

void SharedGraphicsCore::drawIntercomKey(
    cairo_t* cr,
    const GuiIntercomKey& key,
    AestheticTheme theme
) {
    cairo_new_path(cr);
    const float x = key.bounds.x;
    const float y = key.bounds.y;
    const float w = key.bounds.w;
    const float h = key.bounds.h;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Outer recess channel (black anodized cutout)
        cairo_set_source_rgba(cr, 0.06, 0.07, 0.08, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        // Subtle bevel border
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.22, 0.24, 0.28, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        // 1. Red Alphanumeric LED Readout Strip (Top: 4-char display)
        const float ledBoxY = y + 3.0f;
        const float ledBoxH = 18.0f;
        cairo_set_source_rgba(cr, 0.04, 0.01, 0.01, 0.95); // Deep ruby acrylic window
        cairo_rectangle(cr, x + 2.0f, ledBoxY, w - 4.0f, ledBoxH);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 0.25, 0.05, 0.05, 1.0);
        cairo_rectangle(cr, x + 2.0f, ledBoxY, w - 4.0f, ledBoxH);
        cairo_stroke(cr);

        // LED text (glowing red 14-segment alphanumeric look)
        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.0);
        // Soft red bloom behind text
        cairo_set_source_rgba(cr, 0.95, 0.20, 0.15, 0.35);
        cairo_move_to(cr, x + 5.0f, ledBoxY + 13.0f);
        cairo_show_text(cr, key.mnemonic.c_str());
        // Core bright LED text
        cairo_set_source_rgba(cr, 1.0, 0.35, 0.30, 1.0);
        cairo_move_to(cr, x + 4.5f, ledBoxY + 12.5f);
        cairo_show_text(cr, key.mnemonic.c_str());

        // 2. Green Tally LED (Listen / Incoming call)
        const float greenLedX = x + (w * 0.5f);
        const float greenLedY = y + 28.0f;
        cairo_new_sub_path(cr);
        cairo_arc(cr, greenLedX, greenLedY, 3.0, 0, 2.0 * M_PI);
        if (key.greenTally || key.listenActive) {
            // Illuminated bright emerald green LED
            cairo_set_source_rgba(cr, 0.20, 1.0, 0.35, 0.4);
            cairo_new_sub_path(cr);
            cairo_arc(cr, greenLedX, greenLedY, 5.5, 0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_new_sub_path(cr);
            cairo_arc(cr, greenLedX, greenLedY, 3.0, 0, 2.0 * M_PI);
            cairo_set_source_rgba(cr, 0.40, 1.0, 0.50, 1.0);
            cairo_fill(cr);
        } else {
            // Dark inactive green lens
            cairo_set_source_rgba(cr, 0.08, 0.22, 0.10, 1.0);
            cairo_fill(cr);
        }

        // 3. Heavy Broadcast Paddle Rocker Switch
        const float padX = x + 3.0f;
        const float padY = y + 36.0f;
        const float padW = w - 6.0f;
        const float padH = h - 42.0f;

        cairo_pattern_t* padPat = cairo_pattern_create_linear(padX, padY, padX, padY + padH);
        if (key.isFunctionKey) {
            // Function keys (A-D) are slightly lighter slate-grey in WBS tradition
            cairo_pattern_add_color_stop_rgba(padPat, 0.0, 0.28, 0.30, 0.33, 1.0);
            cairo_pattern_add_color_stop_rgba(padPat, 0.5, 0.20, 0.22, 0.25, 1.0);
            cairo_pattern_add_color_stop_rgba(padPat, 1.0, 0.15, 0.16, 0.18, 1.0);
        } else {
            // Destination keys are textured jet bakelite
            cairo_pattern_add_color_stop_rgba(padPat, 0.0, 0.20, 0.21, 0.23, 1.0);
            cairo_pattern_add_color_stop_rgba(padPat, 0.5, 0.12, 0.13, 0.14, 1.0);
            cairo_pattern_add_color_stop_rgba(padPat, 1.0, 0.08, 0.08, 0.09, 1.0);
        }
        cairo_set_source(cr, padPat);
        cairo_rectangle(cr, padX, padY, padW, padH);
        cairo_fill(cr);
        cairo_pattern_destroy(padPat);

        // Paddle 3D Bevel highlight
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.35, 0.38, 0.42, 0.8);
        cairo_move_to(cr, padX, padY + padH);
        cairo_line_to(cr, padX, padY);
        cairo_line_to(cr, padX + padW, padY);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        cairo_move_to(cr, padX + padW, padY);
        cairo_line_to(cr, padX + padW, padY + padH);
        cairo_line_to(cr, padX, padY + padH);
        cairo_stroke(cr);

        // Horizontal tactile white registration stripe across center of paddle
        cairo_set_source_rgba(cr, 0.85, 0.85, 0.88, 0.8);
        cairo_rectangle(cr, padX + 4.0f, padY + padH * 0.5f - 1.0f, padW - 8.0f, 2.0f);
        cairo_fill(cr);

        // 4. Red Tally LED (Talk / PTT active at bottom of paddle)
        const float redLedX = x + (w * 0.5f);
        const float redLedY = padY + padH - 10.0f;
        cairo_new_sub_path(cr);
        cairo_arc(cr, redLedX, redLedY, 3.0, 0, 2.0 * M_PI);
        if (key.redTally || key.talkActive) {
            // Bright red glowing PTT tally
            cairo_set_source_rgba(cr, 1.0, 0.15, 0.15, 0.45);
            cairo_new_sub_path(cr);
            cairo_arc(cr, redLedX, redLedY, 6.0, 0, 2.0 * M_PI);
            cairo_fill(cr);
            cairo_new_sub_path(cr);
            cairo_arc(cr, redLedX, redLedY, 3.0, 0, 2.0 * M_PI);
            cairo_set_source_rgba(cr, 1.0, 0.30, 0.25, 1.0);
            cairo_fill(cr);
        } else {
            // Inactive dark red lens
            cairo_set_source_rgba(cr, 0.25, 0.06, 0.06, 1.0);
            cairo_fill(cr);
        }
    } else {
        // Technical CAD manual drawing mode
        cairo_new_path(cr);
        cairo_set_source_rgba(cr, 0.98, 0.98, 0.96, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        // Mnemonic box
        cairo_rectangle(cr, x + 2.0f, y + 2.0f, w - 4.0f, 18.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.0);
        cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        cairo_move_to(cr, x + 5.0f, y + 15.0f);
        cairo_show_text(cr, key.mnemonic.c_str());
        cairo_new_path(cr);

        // Tallies (Circles)
        cairo_new_sub_path(cr);
        cairo_arc(cr, x + w * 0.5f, y + 28.0f, 2.5, 0, 2.0 * M_PI);
        if (key.greenTally || key.listenActive) cairo_fill(cr); else cairo_stroke(cr);

        // Paddle outline
        const float padX = x + 3.0f;
        const float padY = y + 36.0f;
        const float padW = w - 6.0f;
        const float padH = h - 42.0f;
        cairo_rectangle(cr, padX, padY, padW, padH);
        cairo_stroke(cr);

        cairo_move_to(cr, padX + 2.0f, padY + padH * 0.5f);
        cairo_line_to(cr, padX + padW - 2.0f, padY + padH * 0.5f);
        cairo_stroke(cr);

        cairo_new_sub_path(cr);
        cairo_arc(cr, x + w * 0.5f, padY + padH - 10.0f, 2.5, 0, 2.0 * M_PI);
        if (key.redTally || key.talkActive) cairo_fill(cr); else cairo_stroke(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawSpeakerGrille(
    cairo_t* cr,
    const Rect& bounds,
    AestheticTheme theme
) {
    cairo_new_path(cr);
    const float cx = bounds.x + bounds.w * 0.5f;
    const float cy = bounds.y + bounds.h * 0.5f;
    const float r = std::min(bounds.w, bounds.h) * 0.5f - 2.0f;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Dark recessed speaker dish
        cairo_pattern_t* dishPat = cairo_pattern_create_radial(cx, cy, 2.0, cx, cy, r);
        cairo_pattern_add_color_stop_rgba(dishPat, 0.0, 0.04, 0.04, 0.05, 1.0);
        cairo_pattern_add_color_stop_rgba(dishPat, 0.8, 0.07, 0.08, 0.09, 1.0);
        cairo_pattern_add_color_stop_rgba(dishPat, 1.0, 0.18, 0.19, 0.22, 1.0);
        cairo_set_source(cr, dishPat);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(dishPat);

        // Metal grille trim ring
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.35, 0.38, 0.42, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_stroke(cr);

        // Perforated hole rings
        cairo_set_source_rgba(cr, 0.02, 0.02, 0.03, 0.95);
        for (float ringR = 5.0f; ringR < r - 3.0f; ringR += 5.0f) {
            const int count = static_cast<int>(2.0f * M_PI * ringR / 4.2f);
            for (int k = 0; k < count; ++k) {
                const float theta = static_cast<float>(k) * (2.0f * M_PI / count);
                const float hx = cx + ringR * std::cos(theta);
                const float hy = cy + ringR * std::sin(theta);
                cairo_new_sub_path(cr);
                cairo_arc(cr, hx, hy, 1.1, 0, 2.0 * M_PI);
                cairo_fill(cr);
            }
        }
    } else {
        cairo_new_path(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_stroke(cr);

        for (float ringR = 6.0f; ringR < r; ringR += 6.0f) {
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, ringR, 0, 2.0 * M_PI);
            cairo_stroke(cr);
        }
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawGooseneckConnector(
    cairo_t* cr,
    const Rect& bounds,
    bool active,
    AestheticTheme theme
) {
    cairo_new_path(cr);
    const float cx = bounds.x + bounds.w * 0.5f;
    const float cy = bounds.y + bounds.h * 0.5f;
    const float r = std::min(bounds.w, bounds.h) * 0.5f - 3.0f;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Die-cast chrome XLR female receptacle flange
        cairo_pattern_t* flangePat = cairo_pattern_create_radial(cx, cy, 2.0, cx, cy, r);
        cairo_pattern_add_color_stop_rgba(flangePat, 0.0, 0.14, 0.15, 0.18, 1.0);
        cairo_pattern_add_color_stop_rgba(flangePat, 0.7, 0.45, 0.48, 0.52, 1.0);
        cairo_pattern_add_color_stop_rgba(flangePat, 1.0, 0.22, 0.24, 0.27, 1.0);
        cairo_set_source(cr, flangePat);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_pattern_destroy(flangePat);

        // Outer flange rim
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.55, 0.58, 0.62, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_stroke(cr);

        // Center insert (black phenolic with 3 pin holes)
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r * 0.65f, 0, 2.0 * M_PI);
        cairo_fill(cr);

        // 3 XLR pins (Gold)
        setColor(cr, Palette::TextGold);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx - 4.5f, cy + 2.0f, 1.6, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx + 4.5f, cy + 2.0f, 1.6, 0, 2.0 * M_PI);
        cairo_fill(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy - 4.5f, 1.6, 0, 2.0 * M_PI);
        cairo_fill(cr);

        // Mic active halo
        if (active) {
            cairo_set_source_rgba(cr, 0.15, 0.90, 0.25, 0.35);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, r + 4.0f, 0, 2.0 * M_PI);
            cairo_stroke(cr);
        }

        // Label: "MIC"
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.0);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, cx - 7.5f, cy + r + 11.0f);
        cairo_show_text(cr, "MIC");
        cairo_new_path(cr);
    } else {
        cairo_new_path(cr);
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r, 0, 2.0 * M_PI);
        cairo_stroke(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, cx, cy, r * 0.65f, 0, 2.0 * M_PI);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.0);
        cairo_move_to(cr, cx - 7.5f, cy + r + 11.0f);
        cairo_show_text(cr, "MIC");
        cairo_new_path(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawDuckingMeter(
    cairo_t* cr,
    const Rect& bounds,
    float duckDb,
    AestheticTheme theme
) {
    cairo_new_path(cr);
    const float x = bounds.x;
    const float y = bounds.y;
    const float w = bounds.w;
    const float h = bounds.h;

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // Meter bezel
        cairo_set_source_rgba(cr, 0.06, 0.07, 0.08, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.25, 0.28, 0.32, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        // Header label: "IFB DUCK"
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 7.5);
        setColor(cr, Palette::TextGold);
        cairo_move_to(cr, x - 4.0f, y - 5.0f);
        cairo_show_text(cr, "DUCK");
        cairo_new_path(cr);

        // 16 Discrete LED segments (0 dB at top to -40 dB at bottom)
        const int numSegs = 16;
        const float segGap = 2.0f;
        const float segH = (h - 6.0f - (numSegs - 1) * segGap) / numSegs;

        // Attenuation is negative dB: 0 dB is top, -40 dB is bottom
        const float normDuck = std::clamp(-duckDb / 40.0f, 0.0f, 1.0f);
        const int activeSegs = static_cast<int>(normDuck * numSegs);

        for (int s = 0; s < numSegs; ++s) {
            const float sy = y + 3.0f + static_cast<float>(s) * (segH + segGap);
            const bool isActive = (s <= activeSegs && activeSegs > 0);

            if (isActive) {
                if (s >= 12) {
                    setColor(cr, Palette::LedRed); // Deep ducking (-30 to -40 dB)
                } else {
                    setColor(cr, Palette::LedAmber); // Moderate ducking (-5 to -25 dB)
                }
            } else {
                cairo_set_source_rgba(cr, 0.16, 0.17, 0.19, 1.0);
            }

            cairo_rectangle(cr, x + 2.0f, sy, w - 4.0f, segH);
            cairo_fill(cr);
        }
    } else {
        cairo_new_path(cr);
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 1.0);
        cairo_rectangle(cr, x, y, w, h);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 7.5);
        cairo_move_to(cr, x - 4.0f, y - 5.0f);
        cairo_show_text(cr, "DUCK");
        cairo_new_path(cr);
    }
    cairo_new_path(cr);
}

void SharedGraphicsCore::drawM472Silkscreen(
    cairo_t* cr,
    float width,
    float height,
    int channelNum,
    AestheticTheme theme)
{
    cairo_save(cr);

    if (theme == AestheticTheme::PhotoRealisticHardware) {
        // -------------------------------------------------------------
        // AUTHENTIC WARD-BECK M472 CONSOLE STRIP (Photo-Realistic)
        // -------------------------------------------------------------
        // 1. Matte Black Anodized Faceplate
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
        cairo_rectangle(cr, 0, 0, width, height);
        cairo_fill(cr);

        // 2. Brushed Aluminum Extruded Side Rails (Exposed Silver Borders)
        // Left Rail
        cairo_pattern_t* railL = cairo_pattern_create_linear(0, 0, 4.0, 0);
        cairo_pattern_add_color_stop_rgba(railL, 0.0, 0.92, 0.94, 0.96, 1.0);
        cairo_pattern_add_color_stop_rgba(railL, 0.4, 0.72, 0.75, 0.78, 1.0);
        cairo_pattern_add_color_stop_rgba(railL, 1.0, 0.28, 0.30, 0.33, 1.0);
        cairo_set_source(cr, railL);
        cairo_rectangle(cr, 0, 0, 3.5, height);
        cairo_fill(cr);
        cairo_pattern_destroy(railL);

        // Right Rail
        cairo_pattern_t* railR = cairo_pattern_create_linear(width - 4.0, 0, width, 0);
        cairo_pattern_add_color_stop_rgba(railR, 0.0, 0.28, 0.30, 0.33, 1.0);
        cairo_pattern_add_color_stop_rgba(railR, 0.6, 0.72, 0.75, 0.78, 1.0);
        cairo_pattern_add_color_stop_rgba(railR, 1.0, 0.92, 0.94, 0.96, 1.0);
        cairo_set_source(cr, railR);
        cairo_rectangle(cr, width - 3.5, 0, 3.5, height);
        cairo_fill(cr);
        cairo_pattern_destroy(railR);

        // 3. Authentic Knurled Slotted Brass Thumbscrews (Top & Bottom)
        auto drawBrassScrew = [&](float cx, float cy, float r) {
            cairo_pattern_t* pat = cairo_pattern_create_radial(cx - r * 0.3, cy - r * 0.3, 1.0, cx, cy, r);
            cairo_pattern_add_color_stop_rgba(pat, 0.0, 0.98, 0.88, 0.52, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 0.6, 0.78, 0.62, 0.25, 1.0);
            cairo_pattern_add_color_stop_rgba(pat, 1.0, 0.40, 0.28, 0.10, 1.0);
            cairo_set_source(cr, pat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, cx, cy, r, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(pat);

            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.15, 0.10, 0.03, 1.0);
            cairo_move_to(cr, cx - r * 0.75, cy);
            cairo_line_to(cr, cx + r * 0.75, cy);
            cairo_stroke(cr);
            cairo_new_path(cr);
        };
        drawBrassScrew(width * 0.5f, 15.0f, 5.0f);
        drawBrassScrew(width * 0.5f, height - 15.0f, 5.0f);

        // 4. Silkscreen Header: "WBS" and "M472"
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13.0);
        cairo_set_source_rgba(cr, 0.95, 0.95, 0.96, 1.0);
        cairo_move_to(cr, 16.0f, 32.0f);
        cairo_show_text(cr, "WBS");
        cairo_new_path(cr);

        cairo_move_to(cr, width - 54.0f, 32.0f);
        cairo_show_text(cr, "M472");
        cairo_new_path(cr);

        // 5. Channel Number Recessed Window [ 25 / 26 ]
        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.45, 0.48, 0.52, 1.0);
        cairo_rectangle(cr, 16.0f, 40.0f, 48.0f, 22.0f);
        cairo_stroke(cr);

        cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 1.0);
        cairo_rectangle(cr, 17.0f, 41.0f, 46.0f, 20.0f);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 14.5);
        cairo_set_source_rgba(cr, 0.96, 0.96, 0.98, 1.0);
        cairo_move_to(cr, 26.0f, 56.0f);
        cairo_show_text(cr, std::to_string(channelNum).c_str());

        // 6. HF Section Silkscreen
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_set_source_rgba(cr, 0.95, 0.95, 0.96, 1.0);
        cairo_move_to(cr, 107.0f, 102.0f);
        cairo_show_text(cr, "HF");
        cairo_new_path(cr);

        // Center detent tick mark straight down to 12 o'clock notch
        cairo_set_line_width(cr, 1.2);
        cairo_move_to(cr, 115.0f, 107.0f);
        cairo_line_to(cr, 115.0f, 118.0f);
        cairo_stroke(cr);

        // HF Gain Scale (+ / - and 15..0..15)
        cairo_set_font_size(cr, 8.5);
        cairo_move_to(cr, 111.0f, 128.0f);
        cairo_show_text(cr, "-");
        cairo_new_path(cr);
        cairo_move_to(cr, 117.0f, 128.0f);
        cairo_show_text(cr, "+");
        cairo_new_path(cr);

        cairo_move_to(cr, 82.0f, 138.0f);  cairo_show_text(cr, "15");
        cairo_new_path(cr);
        cairo_move_to(cr, 80.0f, 153.0f);  cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 88.0f, 168.0f);  cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 100.0f, 178.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 113.0f, 182.0f); cairo_show_text(cr, "0");
        cairo_new_path(cr); // Detent 0 at bottom!
        cairo_move_to(cr, 126.0f, 178.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 137.0f, 168.0f); cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 142.0f, 153.0f); cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 139.0f, 138.0f); cairo_show_text(cr, "15");
        cairo_new_path(cr);

        // 7. MF Section ("The Little Line", The Text, The Spacing)
        // Stepped Frequency markings around yellow frequency knob (center: 48, 252)
        cairo_set_font_size(cr, 8.0);
        cairo_move_to(cr, 22.0f, 238.0f); cairo_show_text(cr, ".8");
        cairo_new_path(cr);
        cairo_move_to(cr, 36.0f, 226.0f); cairo_show_text(cr, "1.6");
        cairo_new_path(cr);
        cairo_move_to(cr, 56.0f, 228.0f); cairo_show_text(cr, "3.2");
        cairo_new_path(cr);
        cairo_move_to(cr, 70.0f, 240.0f); cairo_show_text(cr, "4.8");
        cairo_new_path(cr);
        cairo_move_to(cr, 70.0f, 256.0f); cairo_show_text(cr, "6.4");
        cairo_new_path(cr);
        cairo_move_to(cr, 38.0f, 288.0f); cairo_show_text(cr, "kHz");
        cairo_new_path(cr);

        // *** The Iconic Little Line ***
        // Starts horizontal from frequency selector, turns 90 degrees down to gain control
        cairo_set_line_width(cr, 1.4);
        cairo_set_source_rgba(cr, 0.95, 0.95, 0.96, 1.0);
        cairo_move_to(cr, 75.0f, 260.0f);
        cairo_line_to(cr, 106.0f, 260.0f);
        cairo_line_to(cr, 106.0f, 328.0f);
        cairo_stroke(cr);

        // The Text "MF" nestled beside the vertical line
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_move_to(cr, 112.0f, 298.0f);
        cairo_show_text(cr, "MF");
        cairo_new_path(cr);

        // MF Gain Scale around yellow gain knob (center: 126, 350)
        cairo_set_font_size(cr, 8.0);
        cairo_move_to(cr, 122.0f, 326.0f); cairo_show_text(cr, "-");
        cairo_new_path(cr);
        cairo_move_to(cr, 128.0f, 326.0f); cairo_show_text(cr, "+");
        cairo_new_path(cr);
        cairo_move_to(cr, 96.0f, 338.0f);  cairo_show_text(cr, "15");
        cairo_new_path(cr);
        cairo_move_to(cr, 93.0f, 352.0f);  cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 99.0f, 368.0f);  cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 111.0f, 378.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 124.0f, 382.0f); cairo_show_text(cr, "0");
        cairo_new_path(cr); // Detent 0 at bottom!
        cairo_move_to(cr, 137.0f, 378.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 148.0f, 368.0f); cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 153.0f, 352.0f); cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 150.0f, 338.0f); cairo_show_text(cr, "15");
        cairo_new_path(cr);

        // Q Switch Silkscreen (Left Column, Y: ~350)
        cairo_set_font_size(cr, 9.5);
        cairo_move_to(cr, 22.0f, 370.0f); cairo_show_text(cr, "H");
        cairo_new_path(cr);

        // Narrow peak curve symbol above H
        cairo_set_line_width(cr, 1.2);
        cairo_move_to(cr, 19.0f, 358.0f);
        cairo_curve_to(cr, 24.0f, 344.0f, 26.0f, 344.0f, 31.0f, 358.0f);
        cairo_stroke(cr);

        cairo_move_to(cr, 44.0f, 370.0f); cairo_show_text(cr, "Q");
        cairo_new_path(cr);

        cairo_move_to(cr, 66.0f, 370.0f); cairo_show_text(cr, "L");
        cairo_new_path(cr);

        // Wide peak curve symbol above L
        cairo_move_to(cr, 62.0f, 358.0f);
        cairo_curve_to(cr, 68.0f, 350.0f, 72.0f, 350.0f, 78.0f, 358.0f);
        cairo_stroke(cr);

        // 8. LF Section ("The Little Line", The Text, The Spacing)
        // Stepped Frequency markings around green frequency knob (center: 48, 460)
        cairo_set_font_size(cr, 8.0);
        cairo_move_to(cr, 16.0f, 446.0f); cairo_show_text(cr, "100");
        cairo_new_path(cr);
        cairo_move_to(cr, 34.0f, 434.0f); cairo_show_text(cr, "140");
        cairo_new_path(cr);
        cairo_move_to(cr, 56.0f, 436.0f); cairo_show_text(cr, "180");
        cairo_new_path(cr);
        cairo_move_to(cr, 70.0f, 464.0f); cairo_show_text(cr, "200");
        cairo_new_path(cr);

        // *** The Iconic Little Line in LF ***
        cairo_set_line_width(cr, 1.4);
        cairo_move_to(cr, 75.0f, 468.0f);
        cairo_line_to(cr, 106.0f, 468.0f);
        cairo_line_to(cr, 106.0f, 536.0f);
        cairo_stroke(cr);

        // The Text "LF" beside the vertical line
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_move_to(cr, 112.0f, 506.0f);
        cairo_show_text(cr, "LF");
        cairo_new_path(cr);

        // LF Gain Scale around green gain knob (center: 126, 558)
        cairo_set_font_size(cr, 8.0);
        cairo_move_to(cr, 122.0f, 534.0f); cairo_show_text(cr, "-");
        cairo_new_path(cr);
        cairo_move_to(cr, 128.0f, 534.0f); cairo_show_text(cr, "+");
        cairo_new_path(cr);
        cairo_move_to(cr, 96.0f, 546.0f);  cairo_show_text(cr, "15");
        cairo_new_path(cr);
        cairo_move_to(cr, 93.0f, 560.0f);  cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 99.0f, 576.0f);  cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 111.0f, 586.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 124.0f, 590.0f); cairo_show_text(cr, "0");
        cairo_new_path(cr); // Detent 0 at bottom!
        cairo_move_to(cr, 137.0f, 586.0f); cairo_show_text(cr, "3");
        cairo_new_path(cr);
        cairo_move_to(cr, 148.0f, 576.0f); cairo_show_text(cr, "6");
        cairo_new_path(cr);
        cairo_move_to(cr, 153.0f, 560.0f); cairo_show_text(cr, "10");
        cairo_new_path(cr);
        cairo_move_to(cr, 150.0f, 546.0f); cairo_show_text(cr, "15");
        cairo_new_path(cr);

        // 9. Bottom Section: EQ In/Out Pushbutton Silkscreen
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        cairo_move_to(cr, 22.0f, 644.0f); cairo_show_text(cr, "E");
        cairo_new_path(cr);
        cairo_move_to(cr, 22.0f, 657.0f); cairo_show_text(cr, "Q");
        cairo_new_path(cr);
    } else {
        // CAD Blueprint Mode
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, width, height);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3, 3, width - 6, height - 6);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13.0);
        cairo_move_to(cr, 16.0f, 32.0f);  cairo_show_text(cr, "WBS");
        cairo_new_path(cr);
        cairo_move_to(cr, width - 54.0f, 32.0f); cairo_show_text(cr, "M472");
        cairo_new_path(cr);

        // Little Lines in CAD mode
        cairo_move_to(cr, 75.0f, 260.0f);
        cairo_line_to(cr, 106.0f, 260.0f);
        cairo_line_to(cr, 106.0f, 328.0f);
        cairo_stroke(cr);

        cairo_move_to(cr, 75.0f, 468.0f);
        cairo_line_to(cr, 106.0f, 468.0f);
        cairo_line_to(cr, 106.0f, 536.0f);
        cairo_stroke(cr);
    }

    cairo_restore(cr);
}

void SharedGraphicsCore::drawR257TurretPanel(
    cairo_t* cr,
    float w,
    float h,
    bool micOn,
    bool coughMute,
    bool talkback,
    float monitorDb,
    float headsetDb,
    int activeSource,
    bool spkMuted,
    float micSignalLevel,
    AestheticTheme theme)
{
    const bool photoReal = (theme == AestheticTheme::PhotoRealisticHardware);

    // 1. Chassis Background (Sloped desktop wedge enclosure)
    if (photoReal) {
        // Outer sloped enclosure: dark charcoal crinkle metal
        cairo_pattern_t* boxPat = cairo_pattern_create_linear(0, 0, 0, h);
        cairo_pattern_add_color_stop_rgba(boxPat, 0.0, 0.14, 0.15, 0.17, 1.0);
        cairo_pattern_add_color_stop_rgba(boxPat, 0.25, 0.10, 0.11, 0.13, 1.0);
        cairo_pattern_add_color_stop_rgba(boxPat, 0.85, 0.08, 0.09, 0.10, 1.0);
        cairo_pattern_add_color_stop_rgba(boxPat, 1.0, 0.12, 0.13, 0.15, 1.0);
        cairo_set_source(cr, boxPat);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);
        cairo_pattern_destroy(boxPat);

        // Subtle side shadow bevels
        cairo_set_line_width(cr, 3.0);
        cairo_set_source_rgba(cr, 0.22, 0.24, 0.28, 0.7);
        cairo_move_to(cr, 1.5f, 0); cairo_line_to(cr, 1.5f, h);
        cairo_stroke(cr);
        cairo_set_source_rgba(cr, 0.04, 0.04, 0.05, 0.8);
        cairo_move_to(cr, w - 1.5f, 0); cairo_line_to(cr, w - 1.5f, h);
        cairo_stroke(cr);

        // Lower front lip chamfer
        cairo_set_source_rgba(cr, 0.06, 0.07, 0.08, 1.0);
        cairo_rectangle(cr, 0, h - 38.0f, w, 38.0f);
        cairo_fill(cr);
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.20, 0.22, 0.25, 0.8);
        cairo_move_to(cr, 0, h - 38.0f); cairo_line_to(cr, w, h - 38.0f);
        cairo_stroke(cr);
    } else {
        // Technical Manual CAD Mode (White card with crisp black drafting lines, strictly without colour)
        cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
        cairo_rectangle(cr, 0, 0, w, h);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, 3.0f, 3.0f, w - 6.0f, h - 6.0f);
        cairo_stroke(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_rectangle(cr, 7.0f, 7.0f, w - 14.0f, h - 14.0f);
        cairo_stroke(cr);

        // Lower lip line
        cairo_move_to(cr, 7.0f, h - 38.0f);
        cairo_line_to(cr, w - 7.0f, h - 38.0f);
        cairo_stroke(cr);
    }

    // 2. Top Designation Strip Window (x: 135 to 445, y: 32, h: 22)
    const float desX = 135.0f;
    const float desY = 32.0f;
    const float desW = 310.0f;
    const float desH = 22.0f;

    if (photoReal) {
        // White / Ivory designation label strip with green trim
        cairo_set_source_rgba(cr, 0.15, 0.65, 0.35, 1.0); // Renaissance Green border
        cairo_rectangle(cr, desX - 3.0f, desY - 3.0f, desW + 6.0f, desH + 6.0f);
        cairo_fill(cr);

        cairo_set_source_rgba(cr, 0.94, 0.96, 0.92, 1.0); // Cream white card
        cairo_rectangle(cr, desX, desY, desW, desH);
        cairo_fill(cr);

        // Center line
        cairo_set_line_width(cr, 0.8);
        cairo_set_source_rgba(cr, 0.20, 0.70, 0.40, 0.7);
        cairo_move_to(cr, desX, desY + desH * 0.5f);
        cairo_line_to(cr, desX + desW, desY + desH * 0.5f);
        cairo_stroke(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, desX, desY, desW, desH);
        cairo_stroke(cr);
        cairo_move_to(cr, desX, desY + desH * 0.5f);
        cairo_line_to(cr, desX + desW, desY + desH * 0.5f);
        cairo_stroke(cr);
    }

    // 3. Status LEDs between button pairs (1-2, 3-4, 5-6, 7-8)
    const float ledXs[] = { 177.0f, 257.0f, 337.0f, 417.0f };
    for (int p = 0; p < 4; ++p) {
        const float lx = ledXs[p];
        const float ly = 85.0f;
        if (photoReal) {
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 3.2f, 0, 2 * M_PI);
            cairo_fill(cr);

            const bool lit = (activeSource / 2 == p);
            if (lit) {
                cairo_set_source_rgba(cr, 0.20, 0.95, 0.40, 1.0);
            } else {
                cairo_set_source_rgba(cr, 0.10, 0.35, 0.18, 0.8);
            }
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 2.2f, 0, 2 * M_PI);
            cairo_fill(cr);
        } else {
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, lx, ly, 2.5f, 0, 2 * M_PI);
            cairo_stroke(cr);
        }
    }

    // 4. Announce Pushbutton Circular Green Bezel Rings (ON, OFF, T/B)
    struct AnnounceButtonDef {
        float cx, cy;
        const char* label;
    };
    const AnnounceButtonDef annBtns[] = {
        { 169.0f, 161.0f, "ON" },
        { 169.0f, 259.0f, "OFF" },
        { 249.0f, 259.0f, "T/B" }
    };

    for (const auto& ab : annBtns) {
        if (photoReal) {
            // Renaissance Green Outer Accent Ring
            cairo_set_line_width(cr, 3.0);
            cairo_set_source_rgba(cr, 0.15, 0.68, 0.35, 0.95);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ab.cx, ab.cy, 28.0f, 0, 2 * M_PI);
            cairo_stroke(cr);

            // Ring Shadow
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 0.9);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ab.cx, ab.cy, 29.5f, 0, 2 * M_PI);
            cairo_stroke(cr);

            // White Silkscreen Text above button
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, ab.label, &ext);
            cairo_set_source_rgba(cr, 0.95, 0.95, 0.95, 1.0);
            cairo_move_to(cr, ab.cx - ext.width * 0.5f, ab.cy - 33.0f);
            cairo_show_text(cr, ab.label);
        cairo_new_path(cr);
        } else {
            // CAD Mode: clean black drafting circle without colour
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ab.cx, ab.cy, 28.0f, 0, 2 * M_PI);
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, ab.label, &ext);
            cairo_move_to(cr, ab.cx - ext.width * 0.5f, ab.cy - 32.0f);
            cairo_show_text(cr, ab.label);
        cairo_new_path(cr);
        }
    }

    // 4b. Microphone Signal Presence & Level "Blinky" Lights
    // 4b-1. Hardware Tally Lamp bezels beside ON and OFF (matching hardware photo at cx = 132.0f)
    const struct TallyDef {
        float cx, cy;
        bool isLit;
        bool isRed; // true for ON (red), false for OFF (white)
    } tallies[] = {
        { 132.0f, 161.0f, micOn, true },
        { 132.0f, 259.0f, !micOn, false }
    };

    for (const auto& tl : tallies) {
        if (photoReal) {
            // Chrome bezel ring
            cairo_set_source_rgba(cr, 0.45, 0.48, 0.52, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, tl.cx, tl.cy, 5.0f, 0, 2 * M_PI);
            cairo_fill(cr);

            // Lens core
            if (tl.isLit) {
                if (tl.isRed) {
                    // Blinky bright red mic live tally with halo
                    cairo_set_source_rgba(cr, 1.0, 0.15, 0.15, 0.35);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, tl.cx, tl.cy, 7.5f, 0, 2 * M_PI);
                    cairo_fill(cr);

                    cairo_set_source_rgba(cr, 1.0, 0.22, 0.22, 1.0);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, tl.cx, tl.cy, 3.5f, 0, 2 * M_PI);
                    cairo_fill(cr);

                    cairo_set_source_rgba(cr, 1.0, 0.85, 0.85, 0.9);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, tl.cx - 1.0f, tl.cy - 1.0f, 1.2f, 0, 2 * M_PI);
                    cairo_fill(cr);
                } else {
                    // Soft white/cream mic off tally
                    cairo_set_source_rgba(cr, 0.85, 0.90, 0.95, 0.35);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, tl.cx, tl.cy, 7.0f, 0, 2 * M_PI);
                    cairo_fill(cr);

                    cairo_set_source_rgba(cr, 0.90, 0.93, 0.96, 1.0);
                    cairo_new_sub_path(cr);
                    cairo_arc(cr, tl.cx, tl.cy, 3.5f, 0, 2 * M_PI);
                    cairo_fill(cr);
                }
            } else {
                cairo_set_source_rgba(cr, 0.12, 0.13, 0.15, 1.0);
                cairo_new_sub_path(cr);
                cairo_arc(cr, tl.cx, tl.cy, 3.5f, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        } else {
            // CAD Mode: strictly monochrome black drafting lines
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, tl.cx, tl.cy, 4.5f, 0, 2 * M_PI);
            cairo_stroke(cr);

            if (tl.isLit) {
                cairo_new_sub_path(cr);
                cairo_arc(cr, tl.cx, tl.cy, 2.5f, 0, 2 * M_PI);
                cairo_fill(cr);
            }
        }
    }

    // 4b-2. Dedicated 5-Segment Broadcast Microphone "Blinky" Signal Meter
    // Positioned cleanly on the left talent deck: x = 52, y = 144
    const float mtrX = 52.0f;
    const float mtrY = 144.0f;
    const float mtrW = 46.0f;
    const float mtrH = 120.0f;

    // Header Silkscreen
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 9.0);
    cairo_text_extents_t sigHdrExt;
    cairo_text_extents(cr, "MIC SIGNAL", &sigHdrExt);

    if (photoReal) {
        cairo_set_source_rgba(cr, 0.88, 0.82, 0.50, 0.9); // Gold silkscreen
        cairo_move_to(cr, mtrX + (mtrW - sigHdrExt.width) * 0.5f, mtrY - 6.0f);
        cairo_show_text(cr, "MIC SIGNAL");
        cairo_new_path(cr);

        // Dark recessed meter bezel
        cairo_set_source_rgba(cr, 0.05, 0.05, 0.06, 1.0);
        cairo_rectangle(cr, mtrX, mtrY, mtrW, mtrH);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.20, 0.22, 0.25, 0.8);
        cairo_rectangle(cr, mtrX, mtrY, mtrW, mtrH);
        cairo_stroke(cr);
    } else {
        // CAD Mode: strictly without colour
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, mtrX + (mtrW - sigHdrExt.width) * 0.5f, mtrY - 6.0f);
        cairo_show_text(cr, "MIC SIGNAL");
        cairo_new_path(cr);

        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_rectangle(cr, mtrX, mtrY, mtrW, mtrH);
        cairo_stroke(cr);
    }

    struct MicLedSeg {
        const char* label;
        float threshold;
        Color litColor;
        Color unlitColor;
    };
    const MicLedSeg segs[5] = {
        { "SIG",  0.05f, { 0.10f, 0.95f, 0.35f, 1.0f }, { 0.05f, 0.16f, 0.08f, 0.9f } }, // Green
        { "-14",  0.22f, { 0.10f, 0.95f, 0.35f, 1.0f }, { 0.05f, 0.16f, 0.08f, 0.9f } }, // Green
        { "-6",   0.42f, { 0.10f, 0.95f, 0.35f, 1.0f }, { 0.05f, 0.16f, 0.08f, 0.9f } }, // Green
        { "0",    0.65f, { 1.00f, 0.70f, 0.05f, 1.0f }, { 0.20f, 0.14f, 0.02f, 0.9f } }, // Amber
        { "PK",   0.88f, { 1.00f, 0.15f, 0.15f, 1.0f }, { 0.22f, 0.04f, 0.04f, 0.9f } }  // Red
    };

    // Draw from bottom (SIG) to top (PK)
    for (int s = 0; s < 5; ++s) {
        const float segY = mtrY + mtrH - 22.0f - s * 22.0f;
        const float ledX = mtrX + 6.0f;
        const float ledW = 16.0f;
        const float ledH = 12.0f;
        const bool isLit = (micSignalLevel >= segs[s].threshold);

        if (photoReal) {
            if (isLit) {
                // Soft glow bloom behind lit LED
                cairo_set_source_rgba(cr, segs[s].litColor.r, segs[s].litColor.g, segs[s].litColor.b, 0.35);
                cairo_rectangle(cr, ledX - 2.0f, segY - 2.0f, ledW + 4.0f, ledH + 4.0f);
                cairo_fill(cr);

                // Lit LED lens core
                cairo_set_source_rgba(cr, segs[s].litColor.r, segs[s].litColor.g, segs[s].litColor.b, 1.0);
                cairo_rectangle(cr, ledX, segY, ledW, ledH);
                cairo_fill(cr);

                // Hot center highlight
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.45);
                cairo_rectangle(cr, ledX + 2.0f, segY + 2.0f, ledW - 4.0f, 3.0f);
                cairo_fill(cr);
            } else {
                // Unlit dark LED acrylic
                cairo_set_source_rgba(cr, segs[s].unlitColor.r, segs[s].unlitColor.g, segs[s].unlitColor.b, segs[s].unlitColor.a);
                cairo_rectangle(cr, ledX, segY, ledW, ledH);
                cairo_fill(cr);

                cairo_set_line_width(cr, 0.8);
                cairo_set_source_rgba(cr, 0.12, 0.13, 0.15, 0.8);
                cairo_rectangle(cr, ledX, segY, ledW, ledH);
                cairo_stroke(cr);
            }

            // Silkscreen text beside LED
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            cairo_set_source_rgba(cr, isLit ? 0.95 : 0.65, isLit ? 0.95 : 0.65, isLit ? 0.95 : 0.65, 1.0);
            cairo_move_to(cr, mtrX + 26.0f, segY + 9.0f);
            cairo_show_text(cr, segs[s].label);
            cairo_new_path(cr);
        } else {
            // CAD Mode: strictly monochrome black and white, no colour
            cairo_set_line_width(cr, 1.0);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_rectangle(cr, ledX, segY, ledW, ledH);

            if (isLit) {
                // Solid black fill for lit state
                cairo_fill(cr);
            } else {
                // Clear white fill with thin black outline for unlit state
                cairo_stroke(cr);
            }

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 8.5);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_move_to(cr, mtrX + 26.0f, segY + 9.0f);
            cairo_show_text(cr, segs[s].label);
            cairo_new_path(cr);
        }
    }

    // 5. Potentiometer Calibration Arcs (MONITOR & HEADSET)
    const struct PotArcDef {
        float cx, cy;
        const char* label;
    } potArcs[] = {
        { 440.0f, 160.0f, "MONITOR" },
        { 440.0f, 260.0f, "HEADSET" }
    };

    for (const auto& pa : potArcs) {
        if (photoReal) {
            // Bold Renaissance Green semi-circular calibration arc
            cairo_set_line_width(cr, 3.5);
            cairo_set_source_rgba(cr, 0.15, 0.68, 0.35, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, pa.cx, pa.cy, 26.0f, 0.75 * M_PI, 2.25 * M_PI);
            cairo_stroke(cr);

            // Label below knob
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, pa.label, &ext);
            cairo_set_source_rgba(cr, 0.95, 0.95, 0.95, 1.0);
            cairo_move_to(cr, pa.cx - ext.width * 0.5f, pa.cy + 34.0f);
            cairo_show_text(cr, pa.label);
        cairo_new_path(cr);
        } else {
            // CAD Mode without colour
            cairo_set_line_width(cr, 1.2);
            cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, pa.cx, pa.cy, 26.0f, 0.75 * M_PI, 2.25 * M_PI);
            cairo_stroke(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 9.5);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, pa.label, &ext);
            cairo_move_to(cr, pa.cx - ext.width * 0.5f, pa.cy + 34.0f);
            cairo_show_text(cr, pa.label);
        cairo_new_path(cr);
        }
    }

    // 6. Renaissance Green "R" Stylized Logo (Bottom-Left)
    if (photoReal) {
        cairo_set_source_rgba(cr, 0.15, 0.68, 0.35, 1.0); // Renaissance Green
        // Stylized R with double Roman pillar legs
        cairo_set_line_width(cr, 2.5);
        cairo_move_to(cr, 38.0f, 302.0f); cairo_line_to(cr, 38.0f, 326.0f);
        cairo_move_to(cr, 42.0f, 302.0f); cairo_line_to(cr, 42.0f, 326.0f);
        cairo_stroke(cr);

        cairo_set_line_width(cr, 2.0);
        cairo_move_to(cr, 35.0f, 302.0f); cairo_line_to(cr, 45.0f, 302.0f);
        cairo_move_to(cr, 35.0f, 326.0f); cairo_line_to(cr, 45.0f, 326.0f);
        cairo_stroke(cr);

        // Loop of R
        cairo_new_sub_path(cr);
        cairo_arc(cr, 46.0f, 308.0f, 6.0f, -0.5 * M_PI, 0.5 * M_PI);
        cairo_stroke(cr);
        // Leg of R
        cairo_move_to(cr, 46.0f, 314.0f); cairo_line_to(cr, 54.0f, 326.0f);
        cairo_stroke(cr);
    } else {
        // CAD Mode R Logo in clean black line
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, 38.0f, 302.0f); cairo_line_to(cr, 38.0f, 326.0f);
        cairo_move_to(cr, 42.0f, 302.0f); cairo_line_to(cr, 42.0f, 326.0f);
        cairo_stroke(cr);

        cairo_move_to(cr, 35.0f, 302.0f); cairo_line_to(cr, 45.0f, 302.0f);
        cairo_move_to(cr, 35.0f, 326.0f); cairo_line_to(cr, 45.0f, 326.0f);
        cairo_stroke(cr);

        cairo_new_sub_path(cr);
        cairo_arc(cr, 46.0f, 308.0f, 6.0f, -0.5 * M_PI, 0.5 * M_PI);
        cairo_stroke(cr);
        cairo_move_to(cr, 46.0f, 314.0f); cairo_line_to(cr, 54.0f, 326.0f);
        cairo_stroke(cr);
    }

    // 7. Horizontal Accent Stripe & Model Silkscreen
    if (photoReal) {
        cairo_set_line_width(cr, 2.5);
        cairo_set_source_rgba(cr, 0.15, 0.68, 0.35, 1.0); // Renaissance Green
        cairo_move_to(cr, 62.0f, 326.0f);
        cairo_line_to(cr, w - 40.0f, 326.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 12.0);
        cairo_set_source_rgba(cr, 0.15, 0.75, 0.38, 1.0);
        cairo_move_to(cr, 260.0f, 320.0f);
        cairo_show_text(cr, "R257-1 ANNOUNCE TURRET");
        cairo_new_path(cr);
    } else {
        cairo_set_line_width(cr, 1.5);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_move_to(cr, 62.0f, 326.0f);
        cairo_line_to(cr, w - 40.0f, 326.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        cairo_move_to(cr, 260.0f, 320.0f);
        cairo_show_text(cr, "R257-1 ANNOUNCE TURRET");
        cairo_new_path(cr);
    }

    // 8. 1/4" Headphone Jack on Front Lower Lip (x: 370, y: 364)
    const float jx = 370.0f;
    const float jy = 364.0f;
    if (photoReal) {
        // Silver hex nut
        cairo_set_source_rgba(cr, 0.65, 0.68, 0.72, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, jx, jy, 8.5f, 0, 2 * M_PI);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.35, 0.38, 0.42, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, jx, jy, 8.5f, 0, 2 * M_PI);
        cairo_stroke(cr);

        // Dark jack aperture (1/4" hole)
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.09, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, jx, jy, 4.5f, 0, 2 * M_PI);
        cairo_fill(cr);
    } else {
        cairo_set_line_width(cr, 1.2);
        cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, jx, jy, 8.5f, 0, 2 * M_PI);
        cairo_stroke(cr);
        cairo_new_sub_path(cr);
        cairo_arc(cr, jx, jy, 4.5f, 0, 2 * M_PI);
        cairo_stroke(cr);
    }
}

void SharedGraphicsCore::drawSignalPath(
    cairo_t* cr,
    float width,
    float height,
    const CircuitDiagramModel& diagram,
    float animPulse,
    AestheticTheme theme)
{
    if (diagram.nodes.empty()) return;

    const bool isWide = (width >= 300.0f);

    cairo_save(cr);

    if (!isWide) {
        // =============================================================
        // VERTICAL CHANNEL STRIP SIGNAL PATH HUD (176 x 770 format)
        // =============================================================
        const float ox = 8.0f;
        const float oy = 52.0f;
        const float ow = width - 16.0f;
        const float oh = height - 105.0f;

        // 1. Semi-transparent smoked HUD backdrop
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            // Drop shadow
            cairo_set_source_rgba(cr, 0.0, 0.0, 0.0, 0.65);
            cairo_rectangle(cr, ox + 3.0f, oy + 4.0f, ow, oh);
            cairo_fill(cr);

            // Smoked chassis plate
            cairo_set_source_rgba(cr, 0.06, 0.07, 0.09, 0.96);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_fill(cr);

            // Subtle green blueprint grid lines
            cairo_set_line_width(cr, 0.5);
            cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.06);
            for (float gy = oy + 18.0f; gy < oy + oh; gy += 18.0f) {
                cairo_move_to(cr, ox, gy);
                cairo_line_to(cr, ox + ow, gy);
                cairo_stroke(cr);
            }
            for (float gx = ox + 18.0f; gx < ox + ow; gx += 18.0f) {
                cairo_move_to(cr, gx, oy);
                cairo_line_to(cr, gx, oy + oh);
                cairo_stroke(cr);
            }

            // High-precision golden border
            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.90, 0.78, 0.45, 0.95);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_stroke(cr);
        } else {
            // CAD Drafting parchment
            cairo_set_source_rgba(cr, 0.98, 0.98, 0.96, 0.97);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_fill(cr);

            // Fine blue drafting millimeter grid
            cairo_set_line_width(cr, 0.5);
            cairo_set_source_rgba(cr, 0.2, 0.4, 0.7, 0.10);
            for (float gy = oy + 16.0f; gy < oy + oh; gy += 16.0f) {
                cairo_move_to(cr, ox, gy);
                cairo_line_to(cr, ox + ow, gy);
                cairo_stroke(cr);
            }

            // CAD Double Border
            cairo_set_line_width(cr, 1.4);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_stroke(cr);
            cairo_set_line_width(cr, 0.7);
            cairo_rectangle(cr, ox + 3.0f, oy + 3.0f, ow - 6.0f, oh - 6.0f);
            cairo_stroke(cr);
        }

        // 2. HUD Header
        const float ledX = ox + 14.0f;
        const float ledY = oy + 18.0f;
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            cairo_pattern_t* lpat = cairo_pattern_create_radial(ledX, ledY, 1.0, ledX, ledY, 6.0);
            cairo_pattern_add_color_stop_rgba(lpat, 0.0, 0.0, 1.0, 0.5, 1.0);
            cairo_pattern_add_color_stop_rgba(lpat, 1.0, 0.0, 0.9, 0.46, 0.0);
            cairo_set_source(cr, lpat);
            cairo_new_sub_path(cr);
            cairo_arc(cr, ledX, ledY, 6.0, 0, 2 * M_PI);
            cairo_fill(cr);
            cairo_pattern_destroy(lpat);
        }
        cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 1.0);
        cairo_new_sub_path(cr);
        cairo_arc(cr, ledX, ledY, 3.2, 0, 2 * M_PI);
        cairo_fill(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 10.5);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, Palette::TextGold);
        } else {
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_move_to(cr, ox + 24.0f, oy + 22.0f);
        cairo_show_text(cr, "SIGNAL PATH SCHEMATIC");
        cairo_new_path(cr);

        // Dividing hairline under header
        cairo_set_line_width(cr, 1.0);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            cairo_set_source_rgba(cr, 0.90, 0.78, 0.45, 0.5);
        } else {
            cairo_set_source_rgba(cr, 0.2, 0.2, 0.2, 0.5);
        }
        cairo_move_to(cr, ox + 10.0f, oy + 32.0f);
        cairo_line_to(cr, ox + ow - 10.0f, oy + 32.0f);
        cairo_stroke(cr);

        // 3. Vertical Signal Flow Nodes
        const size_t numNodes = diagram.nodes.size();
        const float topY = oy + 44.0f;
        const float bottomY = oy + oh - 85.0f;
        const float availH = bottomY - topY;
        const float nodeH = 46.0f;
        const float nodeW = ow - 24.0f;
        const float nodeX = ox + 12.0f;
        const float spacing = (numNodes > 1) ? ((availH - numNodes * nodeH) / (numNodes - 1)) : 0.0f;

        // Central Vertical Signal Bus
        const float busX = ox + ow * 0.5f;
        cairo_set_line_width(cr, 2.0);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.65);
        } else {
            cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 0.85);
        }
        cairo_move_to(cr, busX, topY);
        cairo_line_to(cr, busX, bottomY + nodeH);
        cairo_stroke(cr);

        // Animated signal flow pulses traveling down the vertical bus
        const float pulsePhase = std::fmod(animPulse * 1.5f, 1.0f);
        for (int p = 0; p < 4; ++p) {
            const float frac = std::fmod(pulsePhase + static_cast<float>(p) * 0.25f, 1.0f);
            const float py = topY + frac * (bottomY + nodeH - topY);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_pattern_t* ppat = cairo_pattern_create_radial(busX, py, 1.0, busX, py, 6.0);
                cairo_pattern_add_color_stop_rgba(ppat, 0.0, 1.0, 0.95, 0.3, 1.0);
                cairo_pattern_add_color_stop_rgba(ppat, 1.0, 0.0, 0.90, 0.46, 0.0);
                cairo_set_source(cr, ppat);
                cairo_new_sub_path(cr);
                cairo_arc(cr, busX, py, 6.0, 0, 2 * M_PI);
                cairo_fill(cr);
                cairo_pattern_destroy(ppat);
            }
            cairo_set_source_rgba(cr, 1.0, 0.9, 0.2, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, busX, py, 2.8, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        // Draw Individual Node Stages
        for (size_t i = 0; i < numNodes; ++i) {
            const auto& node = diagram.nodes[i];
            const float ny = topY + i * (nodeH + spacing);

            // Node Background Capsule
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_set_source_rgba(cr, 0.10, 0.12, 0.16, 0.95);
                cairo_rectangle(cr, nodeX, ny, nodeW, nodeH);
                cairo_fill(cr);

                cairo_set_line_width(cr, 1.2);
                cairo_set_source_rgba(cr, node.borderColor.r, node.borderColor.g, node.borderColor.b, 0.85);
                cairo_rectangle(cr, nodeX, ny, nodeW, nodeH);
                cairo_stroke(cr);
            } else {
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
                cairo_rectangle(cr, nodeX, ny, nodeW, nodeH);
                cairo_fill(cr);

                cairo_set_line_width(cr, 1.2);
                cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
                cairo_rectangle(cr, nodeX, ny, nodeW, nodeH);
                cairo_stroke(cr);
            }

            // Left Stage Badge / Index
            const float badgeW = 22.0f;
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_set_source_rgba(cr, node.borderColor.r, node.borderColor.g, node.borderColor.b, 0.35);
                cairo_rectangle(cr, nodeX, ny, badgeW, nodeH);
                cairo_fill(cr);
            } else {
                cairo_set_source_rgba(cr, 0.90, 0.90, 0.90, 1.0);
                cairo_rectangle(cr, nodeX, ny, badgeW, nodeH);
                cairo_fill(cr);
            }

            // Stage Number
            cairo_select_font_face(cr, "Monospace", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.0);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.95);
            } else {
                cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            }
            char numBuf[8];
            std::snprintf(numBuf, sizeof(numBuf), "0%d", static_cast<int>(i + 1));
            cairo_move_to(cr, nodeX + 4.0f, ny + 27.0f);
            cairo_show_text(cr, numBuf);
        cairo_new_path(cr);

            // Node Name / Label
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 11.0);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                setColor(cr, Palette::TextWhite);
            } else {
                cairo_set_source_rgba(cr, 0.08, 0.08, 0.08, 1.0);
            }
            cairo_move_to(cr, nodeX + badgeW + 6.0f, ny + 18.0f);
            cairo_show_text(cr, node.title.c_str());

            // Node Description / Circuit Details
            cairo_set_font_size(cr, 9.0);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                setColor(cr, Palette::TextGold);
            } else {
                cairo_set_source_rgba(cr, 0.35, 0.35, 0.35, 1.0);
            }
            cairo_move_to(cr, nodeX + badgeW + 6.0f, ny + 34.0f);
            cairo_show_text(cr, node.techDetail.c_str());

            // Active Signal Tally Dot on Right
            const float dotX = nodeX + nodeW - 10.0f;
            const float dotY = ny + nodeH * 0.5f;
            cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.9);
            cairo_new_sub_path(cr);
            cairo_arc(cr, dotX, dotY, 2.8, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        // 4. Theoretical Notes & Circuit Philosophy Box
        const float infoY = bottomY + nodeH + 10.0f;
        const float infoH = (oy + oh - 30.0f) - infoY;
        if (infoH > 22.0f) {
            cairo_set_source_rgba(cr, 0.08, 0.09, 0.12, 0.7);
            cairo_rectangle(cr, nodeX, infoY, nodeW, infoH);
            cairo_fill(cr);

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
            cairo_set_font_size(cr, 8.0);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                setColor(cr, Palette::TextDim);
            } else {
                cairo_set_source_rgba(cr, 0.4, 0.4, 0.4, 1.0);
            }
            cairo_move_to(cr, nodeX + 5.0f, infoY + 11.0f);
            cairo_show_text(cr, "CIRCUIT SPECIFICATION:");
        cairo_new_path(cr);
            std::string expl = diagram.theoreticalExplanation;
            if (expl.length() > 55) expl = expl.substr(0, 52) + "...";
            cairo_move_to(cr, nodeX + 5.0f, infoY + 22.0f);
            cairo_show_text(cr, expl.c_str());
        }

        // 5. Interactive Dismissal Banner at Bottom (Pointing to Bottom Screw)
        const float footY = oy + oh - 22.0f;
        cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.20);
        cairo_rectangle(cr, ox + 10.0f, footY, ow - 20.0f, 18.0f);
        cairo_fill(cr);

        cairo_set_line_width(cr, 1.0);
        cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.70);
        cairo_rectangle(cr, ox + 10.0f, footY, ow - 20.0f, 18.0f);
        cairo_stroke(cr);

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 8.5);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, Palette::TextWhite);
        } else {
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_move_to(cr, ox + 16.0f, footY + 12.0f);
        cairo_show_text(cr, "[ PUSH BOTTOM SCREW TO CLOSE ]");
        cairo_new_path(cr);
    } else {
        // =============================================================
        // WIDESCREEN SIGNAL PATH BLUEPRINT (Master Strip, POD22, XTM-4)
        // =============================================================
        const float ox = 24.0f;
        const float oy = 36.0f;
        const float ow = width - 48.0f;
        const float oh = height - 76.0f;

        if (theme == AestheticTheme::PhotoRealisticHardware) {
            cairo_set_source_rgba(cr, 0.05, 0.06, 0.08, 0.97);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_fill(cr);

            // Technical grid
            cairo_set_line_width(cr, 0.5);
            cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.05);
            for (float gy = oy; gy < oy + oh; gy += 24.0f) {
                cairo_move_to(cr, ox, gy);
                cairo_line_to(cr, ox + ow, gy);
                cairo_stroke(cr);
            }
            for (float gx = ox; gx < ox + ow; gx += 24.0f) {
                cairo_move_to(cr, gx, oy);
                cairo_line_to(cr, gx, oy + oh);
                cairo_stroke(cr);
            }

            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.90, 0.78, 0.45, 0.9);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_stroke(cr);
        } else {
            cairo_set_source_rgba(cr, 0.98, 0.98, 0.96, 0.98);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_fill(cr);

            cairo_set_line_width(cr, 1.5);
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            cairo_rectangle(cr, ox, oy, ow, oh);
            cairo_stroke(cr);
        }

        // Header Title
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 13.0);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, Palette::TextGold);
        } else {
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_move_to(cr, ox + 18.0f, oy + 26.0f);
        cairo_show_text(cr, diagram.circuitTitle.c_str());

        // Horizontal Nodes
        const size_t numNodes = diagram.nodes.size();
        const float startX = ox + 24.0f;
        const float endX = ox + ow - 24.0f;
        const float availW = endX - startX;
        const float nodeW = 100.0f;
        const float nodeH = 48.0f;
        const float nodeY = oy + 65.0f;
        const float spacing = (numNodes > 1) ? ((availW - numNodes * nodeW) / (numNodes - 1)) : 0.0f;

        // Draw horizontal connecting wires & pulses
        cairo_set_line_width(cr, 2.0);
        cairo_set_source_rgba(cr, 0.0, 0.90, 0.46, 0.6);
        cairo_move_to(cr, startX, nodeY + nodeH * 0.5f);
        cairo_line_to(cr, endX, nodeY + nodeH * 0.5f);
        cairo_stroke(cr);

        const float pulsePhase = std::fmod(animPulse * 1.5f, 1.0f);
        for (int p = 0; p < 5; ++p) {
            const float frac = std::fmod(pulsePhase + static_cast<float>(p) * 0.2f, 1.0f);
            const float px = startX + frac * availW;
            cairo_set_source_rgba(cr, 1.0, 0.9, 0.2, 1.0);
            cairo_new_sub_path(cr);
            cairo_arc(cr, px, nodeY + nodeH * 0.5f, 3.0, 0, 2 * M_PI);
            cairo_fill(cr);
        }

        // Draw Nodes
        for (size_t i = 0; i < numNodes; ++i) {
            const auto& node = diagram.nodes[i];
            const float nx = startX + i * (nodeW + spacing);

            if (theme == AestheticTheme::PhotoRealisticHardware) {
                cairo_set_source_rgba(cr, 0.10, 0.12, 0.16, 0.95);
                cairo_rectangle(cr, nx, nodeY, nodeW, nodeH);
                cairo_fill(cr);

                cairo_set_line_width(cr, 1.2);
                cairo_set_source_rgba(cr, node.borderColor.r, node.borderColor.g, node.borderColor.b, 0.85);
                cairo_rectangle(cr, nx, nodeY, nodeW, nodeH);
                cairo_stroke(cr);
            } else {
                cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 1.0);
                cairo_rectangle(cr, nx, nodeY, nodeW, nodeH);
                cairo_fill(cr);

                cairo_set_line_width(cr, 1.2);
                cairo_set_source_rgba(cr, 0.15, 0.15, 0.15, 1.0);
                cairo_rectangle(cr, nx, nodeY, nodeW, nodeH);
                cairo_stroke(cr);
            }

            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 10.5);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                setColor(cr, Palette::TextWhite);
            } else {
                cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
            }
            cairo_move_to(cr, nx + 6.0f, nodeY + 18.0f);
            cairo_show_text(cr, node.title.c_str());

            cairo_set_font_size(cr, 8.5);
            if (theme == AestheticTheme::PhotoRealisticHardware) {
                setColor(cr, Palette::TextGold);
            } else {
                cairo_set_source_rgba(cr, 0.35, 0.35, 0.35, 1.0);
            }
            cairo_move_to(cr, nx + 6.0f, nodeY + 34.0f);
            cairo_show_text(cr, node.techDetail.c_str());
        }

        // Theoretical Explanation
        cairo_set_font_size(cr, 9.5);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, Palette::TextDim);
        } else {
            cairo_set_source_rgba(cr, 0.3, 0.3, 0.3, 1.0);
        }
        cairo_move_to(cr, ox + 18.0f, nodeY + nodeH + 30.0f);
        cairo_show_text(cr, diagram.theoreticalExplanation.c_str());

        // Footer Dismiss
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9.0);
        if (theme == AestheticTheme::PhotoRealisticHardware) {
            setColor(cr, Palette::TextGold);
        } else {
            cairo_set_source_rgba(cr, 0.1, 0.1, 0.1, 1.0);
        }
        cairo_move_to(cr, ox + ow - 240.0f, oy + oh - 14.0f);
        cairo_show_text(cr, "[ PUSH BOTTOM SCREW TO CLOSE ]");
        cairo_new_path(cr);
    }

    cairo_restore(cr);
}

static cairo_status_t svgStreamWriter(void* closure, const unsigned char* data, unsigned int length) {
    auto* str = static_cast<std::string*>(closure);
    str->append(reinterpret_cast<const char*>(data), length);
    return CAIRO_STATUS_SUCCESS;
}

std::string SharedGraphicsCore::renderModuleSvg(uint32_t moduleIndex, AestheticTheme theme, bool showSignalPath, int podChannelMode, bool isConfigOpen) {
    PluginGuiModel m = createPluginGuiModel(moduleIndex);
    m.theme = theme;
    m.showSignalPath = showSignalPath;
    m.isBottomScrewPushed = showSignalPath;
    m.podChannelMode = podChannelMode;
    m.isConfigOpen = isConfigOpen;

    std::string svgData;
    cairo_surface_t* surface = cairo_svg_surface_create_for_stream(svgStreamWriter, &svgData, m.width, m.height);
    cairo_t* cr = cairo_create(surface);

    const bool isPod22 = (m.moduleIndex == 8 || m.modelCode == "POD22A" || m.modelCode == "POD22");
    const bool isCustomFullPanel = isPod22 || (m.modelCode == "R257") || (m.modelCode == "M405D");

    // 1. Chassis
    drawConsoleChassis(cr, m.width, m.height, m.title.c_str(), m.subtitle.c_str(), m.modelCode.c_str(), theme, m.isBottomScrewPushed, m.showSignalPath);

    // 2. Knobs (Custom full panels draw their own authentic knobs)
    if (!isCustomFullPanel) {
        for (const auto& knob : m.knobs) {
            drawKnob(cr, knob, false, false, theme);
        }
    }

    // 3. Buttons (Custom full panels draw their own authentic buttons)
    if (!isCustomFullPanel) {
        for (const auto& btn : m.buttons) {
            drawButton(cr, btn, false, theme);
        }
    }

    // 4. Faders
    for (const auto& fader : m.faders) {
        drawFader(cr, fader, false, false, theme);
    }

    // 5. 57-segment Live Bargraphs (POD22)
    if (m.hasMeters) {
        if (isPod22) {
            float vuSim[64] = { 0 }, ppmSim[64] = { 0 }, peakSim[64] = { 0 };
            bool stickySim[64] = { false };
            vuSim[0] = -14.2f; vuSim[1] = -14.8f;
            ppmSim[0] = -10.0f; ppmSim[1] = -10.6f;
            peakSim[0] = -3.0f; peakSim[1] = -3.2f;
            vuSim[2] = -12.0f; vuSim[3] = -18.5f; vuSim[4] = -16.0f; vuSim[5] = -16.2f;
            for (int i = 0; i < 64; ++i) {
                if (i >= 6) vuSim[i] = -24.0f + 14.0f * std::sin(i * 0.45f);
                if (i >= 2) {
                    ppmSim[i] = vuSim[i] + 4.0f;
                    peakSim[i] = vuSim[i] + 7.0f;
                }
            }
            drawPod22Panel(cr, m.width, m.height, m.podChannelMode, m.isConfigOpen, vuSim, ppmSim, peakSim, stickySim, 0.92f, m, theme);
        } else {
            drawMeter57(cr, m.vuMeterRect.x, m.vuMeterRect.y, m.vuMeterRect.w, m.vuMeterRect.h, 38, 44, 49, false, theme);
            drawMeter57(cr, m.ppmMeterRect.x, m.ppmMeterRect.y, m.ppmMeterRect.w, m.ppmMeterRect.h, 36, 42, 48, false, theme);
            drawCorrelationBar(cr, m.correlationRect.x, m.correlationRect.y, m.correlationRect.w, m.correlationRect.h, 2, theme);
        }
    }

    // Aesthetic Theme Toggle and Web Remote Badge for non-POD22 modules (POD22 draws them inside drawPod22Panel)
    if (!isPod22) {
        drawThemeToggle(cr, m.themeToggleRect, theme);
        drawWebRemoteBadge(cr, m.webRemoteRect, theme, m.modelCode);
    }

    // 6. Dual Vertical Edgewise VU Meters (M406, M466, M467, M480, Master Strip)
    if (m.hasEdgewiseMeters) {
        drawVerticalEdgewiseMeter(cr, m.edgewiseMeter1Rect.x, m.edgewiseMeter1Rect.y, m.edgewiseMeter1Rect.w, m.edgewiseMeter1Rect.h, 0.88f, m.edgewiseMeter1Label.c_str(), theme);
        drawVerticalEdgewiseMeter(cr, m.edgewiseMeter2Rect.x, m.edgewiseMeter2Rect.y, m.edgewiseMeter2Rect.w, m.edgewiseMeter2Rect.h, 0.70f, m.edgewiseMeter2Label.c_str(), theme);
    }

    // 7. XTM-4 Quad Analog Meters
    if (m.modelCode == "XTM4") {
        drawXtm4Panel(cr, m.width, m.height, 0.72f, 0.50f, 0.68f, 0.45f, 0.85f, "A1   +4", theme);
    }

    // 7b. XTM 5.1 Precision Surround Test Meter (6 Analog Movements)
    if (m.modelCode == "XTM51") {
        drawXtm51Panel(cr, m.width, m.height, 0.74f, 0.71f, 0.78f, 0.62f, 0.58f, 0.55f, 0.92f, "5.1  +4", theme);
    }

    // 7c. XTM32 Precision Matrix Meter Bridge (32 Meters)
    if (m.modelCode == "XTM32") {
        xtm_matrix::XtmMatrixState state(32);
        drawXtmMatrixPanel(cr, m.width, m.height, state, "XTM-32 MATRIX PRECISION METER BRIDGE", "XTM32", theme);
    }

    // 7d. XTM64 Precision Matrix Meter Bridge (64 Meters)
    if (m.modelCode == "XTM64") {
        xtm_matrix::XtmMatrixState state(64);
        drawXtmMatrixPanel(cr, m.width, m.height, state, "XTM-64 MATRIX PRECISION METER BRIDGE", "XTM64", theme);
    }

    // 7e. M466 Compressor / Limiter (Photo-authentic front panel)
    if (m.modelCode == "M466") {
        drawM466Panel(cr, m.width, m.height, 10.0f, 0.0f, 0.5f, 3500.0f, -10.0f, 2.0f, 1.0f, true, false, false, true, true, false, false, 0.0f, theme);
    }

    // 7f. M468 De-Esser / Anti-Sibilance Controller
    if (m.modelCode == "M468") {
        drawM468Panel(cr, m.width, m.height, 5000.0f, -12.0f, 8.0f, 1.5f, 0.08f, true, false, false, true, false, 0.0f, theme);
    }

    // 8. Intercom Station Panel (M7880)
    if (m.isIntercomStation) {
        drawGooseneckConnector(cr, m.gooseneckRect, false, theme);
        drawSpeakerGrille(cr, m.speakerGrilleRect, theme);
        drawDuckingMeter(cr, m.duckingMeterRect, -20.0f, theme);
        for (const auto& key : m.intercomKeys) {
            drawIntercomKey(cr, key, theme);
        }
    }

    // 9. Interactive Signal Path HUD
    if (m.showSignalPath) {
        drawSignalPath(cr, m.width, m.height, m.circuitDiagram, 0.45f, theme);
    }

    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return svgData;
}

} // namespace wbs::gui

