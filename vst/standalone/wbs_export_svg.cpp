#include "../core/SharedGraphicsCore.hpp"
#include "../core/ModuleGuiLayouts.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <cmath>

int main(int argc, char* argv[]) {
    std::string outDir = "/home/anthony/Documents/GitProjects/WBSps.ca/2030.env/web/static/svg";
    if (argc > 1) outDir = argv[1];

    std::cout << "Exporting all Ward-Beck module SVGs to: " << outDir << std::endl;

    for (uint32_t i = 0; i <= 21; ++i) {
        // 1. Photo-Realistic Hardware
        std::string svgReal = wbs::gui::SharedGraphicsCore::renderModuleSvg(i, wbs::gui::AestheticTheme::PhotoRealisticHardware, false);
        std::ofstream fReal(outDir + "/module_" + std::to_string(i) + "_real.svg");
        fReal << svgReal;

        // 2. Technical Manual CAD
        std::string svgCad = wbs::gui::SharedGraphicsCore::renderModuleSvg(i, wbs::gui::AestheticTheme::TechnicalManualDrawing, false);
        std::ofstream fCad(outDir + "/module_" + std::to_string(i) + "_cad.svg");
        fCad << svgCad;

        // 3. Signal Path Easter Egg
        std::string svgSignal = wbs::gui::SharedGraphicsCore::renderModuleSvg(i, wbs::gui::AestheticTheme::PhotoRealisticHardware, true);
        std::ofstream fSignal(outDir + "/module_" + std::to_string(i) + "_signal.svg");
        fSignal << svgSignal;

        // Export POD22 specific variants (Stereo, 5.1, 32, 64, and Config Drawer)
        if (i == 8) {
            const char* modes[] = { "stereo", "51", "32", "64" };
            for (int m = 0; m < 4; ++m) {
                std::string sReal = wbs::gui::SharedGraphicsCore::renderModuleSvg(8, wbs::gui::AestheticTheme::PhotoRealisticHardware, false, m, false);
                std::ofstream ofReal(outDir + "/module_8_" + modes[m] + "_real.svg");
                ofReal << sReal;

                std::string sCad = wbs::gui::SharedGraphicsCore::renderModuleSvg(8, wbs::gui::AestheticTheme::TechnicalManualDrawing, false, m, false);
                std::ofstream ofCad(outDir + "/module_8_" + modes[m] + "_cad.svg");
                ofCad << sCad;
            }

            // Also export with Config Drawer open
            std::string cfgReal = wbs::gui::SharedGraphicsCore::renderModuleSvg(8, wbs::gui::AestheticTheme::PhotoRealisticHardware, false, 0, true);
            std::ofstream ofCfg(outDir + "/module_8_config_real.svg");
            ofCfg << cfgReal;

            // Direct Cairo PNG Export for review & embedding
            std::string artifactDir = "/home/anthony/.gemini/antigravity-cli/brain/13da3b1f-424d-4946-939a-c662eda9ecd6";
            auto exportPod22Png = [&](int mode, bool isCfg, const std::string& pngName) {
                wbs::gui::PluginGuiModel gm = wbs::gui::createPluginGuiModel(8);
                gm.podChannelMode = mode;
                gm.isConfigOpen = isCfg;
                const int pw = static_cast<int>(gm.width * 1.5f);
                const int ph = static_cast<int>(gm.height * 1.5f);
                cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
                cairo_t* cr = cairo_create(surf);
                cairo_scale(cr, 1.5, 1.5);
                wbs::gui::SharedGraphicsCore::drawConsoleChassis(cr, gm.width, gm.height, gm.title.c_str(), gm.subtitle.c_str(), gm.modelCode.c_str(), gm.theme, false, false);
                float vuSim[64] = { 0 }, ppmSim[64] = { 0 }, peakSim[64] = { 0 };
                bool stickySim[64] = { false };
                vuSim[0] = -14.2f; vuSim[1] = -14.8f;
                ppmSim[0] = -10.0f; ppmSim[1] = -10.6f;
                peakSim[0] = -3.0f; peakSim[1] = -3.2f;
                vuSim[2] = -12.0f; vuSim[3] = -18.5f; vuSim[4] = -16.0f; vuSim[5] = -16.2f;
                for (int ch = 0; ch < 64; ++ch) {
                    if (ch >= 6) vuSim[ch] = -24.0f + 14.0f * std::sin(ch * 0.45f);
                    if (ch >= 2) {
                        ppmSim[ch] = vuSim[ch] + 4.0f;
                        peakSim[ch] = vuSim[ch] + 7.0f;
                    }
                }
                wbs::gui::SharedGraphicsCore::drawPod22Panel(cr, gm.width, gm.height, mode, isCfg, vuSim, ppmSim, peakSim, stickySim, 0.92f, gm, wbs::gui::AestheticTheme::PhotoRealisticHardware);
                cairo_surface_write_to_png(surf, (artifactDir + "/" + pngName).c_str());
                cairo_destroy(cr);
                cairo_surface_destroy(surf);
            };

            exportPod22Png(0, false, "pod22_stereo.png");
            exportPod22Png(1, false, "pod22_51_surround.png");
            exportPod22Png(2, false, "pod22_32_inputs.png");
            exportPod22Png(3, false, "pod22_64_inputs.png");
            exportPod22Png(0, true,  "pod22_config_drawer.png");
        }

        // Export M405D Extended Range Meter PNGs
        if (i == 21) {
            std::string artifactDir = "/home/anthony/.gemini/antigravity-cli/brain/13da3b1f-424d-4946-939a-c662eda9ecd6";
            auto exportM405DPng = [&](wbs::gui::AestheticTheme theme, bool showSignal, const std::string& pngName) {
                wbs::gui::PluginGuiModel gm = wbs::gui::createPluginGuiModel(21);
                gm.theme = theme;
                gm.showSignalPath = showSignal;
                const int pw = static_cast<int>(gm.width * 1.5f);
                const int ph = static_cast<int>(gm.height * 1.5f);
                cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
                cairo_t* cr = cairo_create(surf);
                cairo_scale(cr, 1.5, 1.5);
                wbs::gui::SharedGraphicsCore::drawM405DPanel(cr, gm.width, gm.height, 0.74f, 0.52f, 0.0f, 0, 0, false, 0.0f, theme);
                if (showSignal) {
                    wbs::gui::SharedGraphicsCore::drawSignalPath(cr, gm.width, gm.height, gm.circuitDiagram, 0.45f, theme);
                }
                cairo_surface_write_to_png(surf, (artifactDir + "/" + pngName).c_str());
                cairo_destroy(cr);
                cairo_surface_destroy(surf);
            };
            exportM405DPng(wbs::gui::AestheticTheme::PhotoRealisticHardware, false, "m405d_hardware.png");
            exportM405DPng(wbs::gui::AestheticTheme::TechnicalManualDrawing, false, "m405d_cad.png");
            exportM405DPng(wbs::gui::AestheticTheme::PhotoRealisticHardware, true,  "m405d_signal.png");
        }
        if (i == 19) {
            std::string artifactDir = "/home/anthony/.gemini/antigravity-cli/brain/6bba5bc3-0bf3-436a-8b3b-d64c29e230a6";
            auto exportR257Png = [&](wbs::gui::AestheticTheme theme, const std::string& pngName) {
                wbs::gui::PluginGuiModel gm = wbs::gui::createPluginGuiModel(19);
                gm.theme = theme;
                const int pw = static_cast<int>(gm.width * 1.5f);
                const int ph = static_cast<int>(gm.height * 1.5f);
                cairo_surface_t* surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
                cairo_t* cr = cairo_create(surf);
                cairo_scale(cr, 1.5, 1.5);
                wbs::gui::SharedGraphicsCore::drawR257TurretPanel(cr, gm.width, gm.height, true, false, false, -6.0f, 0.0f, 0, true, 0.72f, theme);
                for (const auto& knob : gm.knobs) {
                    wbs::gui::SharedGraphicsCore::drawKnob(cr, knob, false, false, theme);
                }
                for (const auto& btn : gm.buttons) {
                    wbs::gui::SharedGraphicsCore::drawButton(cr, btn, false, theme);
                }
                cairo_surface_write_to_png(surf, (artifactDir + "/" + pngName).c_str());
                cairo_destroy(cr);
                cairo_surface_destroy(surf);
            };
            exportR257Png(wbs::gui::AestheticTheme::PhotoRealisticHardware, "r257_turret_real.png");
            exportR257Png(wbs::gui::AestheticTheme::TechnicalManualDrawing, "r257_turret_cad.png");
        }

        std::cout << "  ✓ Module " << i << " SVGs exported." << std::endl;
    }
    std::cout << "All SVGs exported successfully!\n";
    return 0;
}
