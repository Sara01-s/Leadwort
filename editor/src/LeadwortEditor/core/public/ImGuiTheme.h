#pragma once

#include <imgui.h>

#include <cstdint>

// =============================================================================
//  Leadwort Editor - "Aurora" dark theme
//
//  A web-flavoured dark UI driven by two accents, each with a fixed job so the
//  interface stays readable while a scene is being edited:
//
//      cyan  -> live state : focus, caret, checkmarks, active tab, docking
//      lilac -> chrome     : buttons, headers, tabs, hover surfaces, scrollbars
//
//  Surfaces are layered the way a design system layers tokens
//  (canvas -> chrome -> panel -> field -> raised), each step slightly lighter
//  and violet-tinted, so both accents keep their contrast wherever they land.
//
//  Metrics assume the 24px Inter loaded by EditorCore: roomy padding, 1px
//  hairlines and soft radii instead of heavy saturated fills.
// =============================================================================

namespace Editor::Core::Theme {

	// 0xRRGGBB like CSS, with opacity kept separate so a single hue can serve at
	// several strengths - the design-token trick, not three hand-tuned colours.
	constexpr ImVec4 Hex(const std::uint32_t rgb, const float alpha = 1.0f) noexcept {
		return ImVec4(
			static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f,
			static_cast<float>((rgb >> 8) & 0xFFu) / 255.0f,
			static_cast<float>(rgb & 0xFFu) / 255.0f,
			alpha
		);
	}

	// --- Surfaces ------------------------------------------------------------
	constexpr std::uint32_t Canvas    { 0x0A0B12 };  // empty dock space, deepest layer
	constexpr std::uint32_t Chrome    { 0x0B0D15 };  // menu bar and tab strip
	constexpr std::uint32_t Panel     { 0x0F111B };  // window body
	constexpr std::uint32_t PanelDim  { 0x0D0F18 };  // window body of an unfocused dock node
	constexpr std::uint32_t Inset     { 0x0A0C14 };  // scrolled regions carved into a panel
	constexpr std::uint32_t Raised    { 0x161A28 };  // popups, menus, table headers
	constexpr std::uint32_t Field     { 0x1A1F2E };  // inputs, drags, combos
	constexpr std::uint32_t FieldHot  { 0x232937 };
	constexpr std::uint32_t Scrim     { 0x05060B };  // dim behind modals

	// --- Hairlines -----------------------------------------------------------
	constexpr std::uint32_t Line      { 0x262C3E };
	constexpr std::uint32_t LineSoft  { 0x1C2130 };

	// --- Ink -----------------------------------------------------------------
	constexpr std::uint32_t Ink       { 0xE4E7F2 };
	constexpr std::uint32_t InkMuted  { 0x767E99 };

	// --- Accents -------------------------------------------------------------
	constexpr std::uint32_t Cyan        { 0x22D3EE };
	constexpr std::uint32_t CyanBright  { 0x7DE9F8 };
	constexpr std::uint32_t Lilac       { 0xA78BFA };
	constexpr std::uint32_t LilacBright { 0xC9B8FF };
}

inline void SetupImGuiStyle() {
	using namespace Editor::Core::Theme;

	ImGuiStyle& style { ImGui::GetStyle() };

	// -- Metrics --------------------------------------------------------------
	style.Alpha = 1.0f;
	style.DisabledAlpha = 0.45f;

	style.WindowPadding = ImVec2(12.0f, 10.0f);
	style.WindowRounding = 8.0f;
	style.WindowBorderSize = 1.0f;
	style.WindowMinSize = ImVec2(180.0f, 100.0f);
	style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
	style.WindowMenuButtonPosition = ImGuiDir_Right;

	style.ChildRounding = 8.0f;
	style.ChildBorderSize = 1.0f;
	style.PopupRounding = 10.0f;
	style.PopupBorderSize = 1.0f;

	style.FramePadding = ImVec2(10.0f, 6.0f);
	style.FrameRounding = 6.0f;
	style.FrameBorderSize = 1.0f;   // 1px outlined inputs, the way web forms read

	style.ItemSpacing = ImVec2(10.0f, 8.0f);
	style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
	style.CellPadding = ImVec2(8.0f, 5.0f);
	style.IndentSpacing = 22.0f;
	style.ColumnsMinSpacing = 8.0f;

	style.ScrollbarSize = 13.0f;
	style.ScrollbarRounding = 10.0f;
	style.ScrollbarPadding = 2.0f;  // inset pill rather than a full-width slab
	style.GrabMinSize = 12.0f;
	style.GrabRounding = 6.0f;

	style.TabRounding = 8.0f;
	style.TabBorderSize = 0.0f;
	style.TabBarBorderSize = 2.0f;
	style.TabBarOverlineSize = 2.5f;  // cyan overline marks the live tab

	style.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesToNodes;
	style.TreeLinesSize = 1.0f;
	style.TreeLinesRounding = 4.0f;

	style.SeparatorSize = 1.0f;
	style.SeparatorTextBorderSize = 1.0f;
	style.SeparatorTextAlign = ImVec2(0.0f, 0.5f);
	style.SeparatorTextPadding = ImVec2(18.0f, 6.0f);

	style.DockingSeparatorSize = 2.0f;

	style.ColorButtonPosition = ImGuiDir_Right;
	style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
	style.SelectableTextAlign = ImVec2(0.0f, 0.5f);

	style.AntiAliasedLines = true;
	style.AntiAliasedLinesUseTex = true;
	style.AntiAliasedFill = true;

	// -- Text -----------------------------------------------------------------
	style.Colors[ImGuiCol_Text] = Hex(Ink);
	style.Colors[ImGuiCol_TextDisabled] = Hex(InkMuted, 0.75f);
	style.Colors[ImGuiCol_TextLink] = Hex(CyanBright);
	style.Colors[ImGuiCol_TextSelectedBg] = Hex(Cyan, 0.28f);

	// -- Surfaces -------------------------------------------------------------
	style.Colors[ImGuiCol_WindowBg] = Hex(Panel);
	style.Colors[ImGuiCol_ChildBg] = Hex(Inset, 0.45f);
	style.Colors[ImGuiCol_PopupBg] = Hex(Raised, 0.98f);
	style.Colors[ImGuiCol_MenuBarBg] = Hex(Chrome);
	style.Colors[ImGuiCol_Border] = Hex(Line);
	style.Colors[ImGuiCol_BorderShadow] = Hex(Scrim, 0.0f);

	// -- Title bars, which also back the tab strip of a dock node --------------
	style.Colors[ImGuiCol_TitleBg] = Hex(Chrome);
	style.Colors[ImGuiCol_TitleBgActive] = Hex(0x11141F);
	style.Colors[ImGuiCol_TitleBgCollapsed] = Hex(Chrome, 0.75f);

	// -- Inputs ---------------------------------------------------------------
	style.Colors[ImGuiCol_FrameBg] = Hex(Field);
	style.Colors[ImGuiCol_FrameBgHovered] = Hex(FieldHot);
	style.Colors[ImGuiCol_FrameBgActive] = Hex(Cyan, 0.16f);
	style.Colors[ImGuiCol_InputTextCursor] = Hex(CyanBright);
	style.Colors[ImGuiCol_CheckMark] = Hex(Cyan);
	style.Colors[ImGuiCol_CheckboxSelectedBg] = Hex(Cyan, 0.18f);
	style.Colors[ImGuiCol_SliderGrab] = Hex(Lilac, 0.85f);
	style.Colors[ImGuiCol_SliderGrabActive] = Hex(Cyan);

	// -- Buttons and headers (tree nodes, selectables, collapsing headers) -----
	style.Colors[ImGuiCol_Button] = Hex(Lilac, 0.16f);
	style.Colors[ImGuiCol_ButtonHovered] = Hex(Lilac, 0.30f);
	style.Colors[ImGuiCol_ButtonActive] = Hex(Lilac, 0.45f);
	style.Colors[ImGuiCol_Header] = Hex(Lilac, 0.20f);
	style.Colors[ImGuiCol_HeaderHovered] = Hex(Lilac, 0.30f);
	style.Colors[ImGuiCol_HeaderActive] = Hex(Lilac, 0.42f);

	// -- Separators and grips -------------------------------------------------
	style.Colors[ImGuiCol_Separator] = Hex(Line);
	style.Colors[ImGuiCol_SeparatorHovered] = Hex(Lilac, 0.55f);
	style.Colors[ImGuiCol_SeparatorActive] = Hex(Cyan, 0.80f);
	style.Colors[ImGuiCol_ResizeGrip] = Hex(Lilac, 0.14f);
	style.Colors[ImGuiCol_ResizeGripHovered] = Hex(Cyan, 0.45f);
	style.Colors[ImGuiCol_ResizeGripActive] = Hex(Cyan, 0.80f);

	// -- Scrollbars -----------------------------------------------------------
	style.Colors[ImGuiCol_ScrollbarBg] = Hex(Canvas, 0.0f);
	style.Colors[ImGuiCol_ScrollbarGrab] = Hex(Lilac, 0.22f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = Hex(Lilac, 0.40f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = Hex(Cyan, 0.60f);

	// -- Tabs: the selected tab merges into the panel below it -----------------
	style.Colors[ImGuiCol_Tab] = Hex(Chrome);
	style.Colors[ImGuiCol_TabHovered] = Hex(Lilac, 0.24f);
	style.Colors[ImGuiCol_TabSelected] = Hex(Panel);
	style.Colors[ImGuiCol_TabSelectedOverline] = Hex(Cyan);
	style.Colors[ImGuiCol_TabDimmed] = Hex(Chrome);
	style.Colors[ImGuiCol_TabDimmedSelected] = Hex(PanelDim);
	style.Colors[ImGuiCol_TabDimmedSelectedOverline] = Hex(Lilac, 0.35f);

	// -- Docking --------------------------------------------------------------
	style.Colors[ImGuiCol_DockingPreview] = Hex(Cyan, 0.30f);
	style.Colors[ImGuiCol_DockingEmptyBg] = Hex(Canvas);

	// -- Tables and trees -----------------------------------------------------
	style.Colors[ImGuiCol_TableHeaderBg] = Hex(Raised);
	style.Colors[ImGuiCol_TableBorderStrong] = Hex(Line);
	style.Colors[ImGuiCol_TableBorderLight] = Hex(LineSoft);
	style.Colors[ImGuiCol_TableRowBg] = Hex(Scrim, 0.0f);
	style.Colors[ImGuiCol_TableRowBgAlt] = Hex(0xFFFFFF, 0.022f);
	style.Colors[ImGuiCol_TreeLines] = Hex(Line);

	// -- Plots ----------------------------------------------------------------
	style.Colors[ImGuiCol_PlotLines] = Hex(Lilac, 0.85f);
	style.Colors[ImGuiCol_PlotLinesHovered] = Hex(CyanBright);
	style.Colors[ImGuiCol_PlotHistogram] = Hex(Cyan, 0.85f);
	style.Colors[ImGuiCol_PlotHistogramHovered] = Hex(CyanBright);

	// -- Drag and drop, navigation, scrims ------------------------------------
	style.Colors[ImGuiCol_DragDropTarget] = Hex(LilacBright, 0.95f);
	style.Colors[ImGuiCol_DragDropTargetBg] = Hex(Lilac, 0.14f);
	style.Colors[ImGuiCol_UnsavedMarker] = Hex(LilacBright, 0.85f);
	style.Colors[ImGuiCol_NavCursor] = Hex(Cyan, 0.85f);
	style.Colors[ImGuiCol_NavWindowingHighlight] = Hex(CyanBright, 0.70f);
	style.Colors[ImGuiCol_NavWindowingDimBg] = Hex(Scrim, 0.55f);
	style.Colors[ImGuiCol_ModalWindowDimBg] = Hex(Scrim, 0.65f);
}
