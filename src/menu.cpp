// The settings menu (Ctrl+O): Dear ImGui over the finished picture, made from the table OPTS. The game's thread feeds it
// the window's messages, the renderer's draws it: one lock around both.
#include "gfx.h"
#include "rt.h"
#include "polish.h"
#include "era_hd.h"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include <algorithm>
#include <mutex>

bool g_menu;
static std::mutex s_mx;
static bool s_ready;
static float s_ui = 1;
static ImFont* s_numbers;
static ImFont* s_serif;
static int s_text;
static POINT s_mouse;

static ImGuiKey key_of(WPARAM w)
{
	switch (w) {
	case VK_TAB: return ImGuiKey_Tab; case VK_LEFT: return ImGuiKey_LeftArrow; case VK_RIGHT: return ImGuiKey_RightArrow;
	case VK_UP: return ImGuiKey_UpArrow; case VK_DOWN: return ImGuiKey_DownArrow; case VK_RETURN: return ImGuiKey_Enter;
	case VK_BACK: return ImGuiKey_Backspace; case VK_DELETE: return ImGuiKey_Delete; case VK_HOME: return ImGuiKey_Home;
	case VK_END: return ImGuiKey_End; case VK_SPACE: return ImGuiKey_Space;
	}
	return ImGuiKey_None;
}

bool menu_message(UINT m, WPARAM w, LPARAM l) // (the game's thread) true: it was ours
{
	if (!g_menu) return false;
	std::lock_guard<std::mutex> k(s_mx);
	if (!s_ready) return m >= WM_KEYFIRST && m <= WM_MOUSELAST;
	ImGuiIO& io = ImGui::GetIO();
	switch (m) {
	case WM_MOUSEMOVE: s_mouse = { (short)LOWORD(l), (short)HIWORD(l) }; return true;
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: s_mouse = { (short)LOWORD(l), (short)HIWORD(l) }; io.AddMousePosEvent((float)s_mouse.x, (float)s_mouse.y); io.AddMouseButtonEvent(0, true); return true;
	case WM_LBUTTONUP: io.AddMouseButtonEvent(0, false); return true;
	case WM_MOUSEWHEEL: io.AddMouseWheelEvent(0, (short)HIWORD(w) / 120.f); return true;
	case WM_KEYDOWN: case WM_KEYUP:
		if (m == WM_KEYDOWN && w == VK_ESCAPE) { menu_open(false); return true; }
		if (w == VK_CONTROL) io.AddKeyEvent(ImGuiMod_Ctrl, m == WM_KEYDOWN);
		if (ImGuiKey i = key_of(w)) io.AddKeyEvent(i, m == WM_KEYDOWN);
		return true;
	case WM_CHAR: io.AddInputCharacter((unsigned)w); return true;
	}
	return m >= WM_KEYFIRST && m <= WM_MOUSELAST;
}

void menu_open(bool on)
{
	if (g_menu && !on) config_save();
	g_menu = on;
}

void lettering_fonts(ImFont*, ImFont*, ImFont*);
static void fonts(float scale)
{
	ImGuiIO& io = ImGui::GetIO();
	if (s_ready) {
		ImGui_ImplOpenGL3_DestroyFontsTexture();
		io.Fonts->Clear();
	}
	s_ui = scale;
	s_text = cfg.ui_text;
	char windows[MAX_PATH];
	GetWindowsDirectoryA(windows, MAX_PATH);
	const std::string dir = std::string(windows) + "\\Fonts\\";
	ImFontConfig fc;
	if (s_text) fc.OversampleV = 2, fc.RasterizerMultiply = 1.07f;
	auto load = [&](const char* name, float pixels, const ImWchar* range = nullptr) -> ImFont* {
		const std::string path = dir + name;
		if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES) return nullptr;
		return io.Fonts->AddFontFromFileTTF(path.c_str(), roundf(pixels * s_ui), &fc, range);
	};
	static const ImWchar latin[] = { 32, 0x17f, 0 };
	if (!load("segoeui.ttf", s_text ? 19.f : 18.f, g_polish ? latin : nullptr)) {
		fc.SizePixels = 13 * s_ui;
		io.Fonts->AddFontDefault(&fc);
	}
	static const ImWchar digits[] = { '0', '9', 0 };
	s_numbers = s_text ? load("seguisb.ttf", 28, digits) : nullptr;
	static const ImWchar letters[] = { 32, 255, 0x100, 0x17f, 0x400, 0x45f, 0x2010, 0x203a, 0 };
	fc.OversampleH = 3, fc.OversampleV = 2;
	fc.RasterizerMultiply = 1.14f;
	s_serif = load("georgiab.ttf", 22, letters);
	fc.RasterizerMultiply = 1.26f;
	lettering_fonts(load("seguisb.ttf", 16, letters), load("georgia.ttf", 20, letters), s_serif);
	ImGuiStyle& st = ImGui::GetStyle();
	st = ImGuiStyle();
	ImGui::StyleColorsDark();
	st.WindowRounding = st.FrameRounding = st.GrabRounding = st.TabRounding = 4;
	st.Colors[ImGuiCol_WindowBg].w = .94f;
	st.ScaleAllSizes(s_ui);
	if (s_ready) ImGui_ImplOpenGL3_CreateFontsTexture();
}

static void labels(const World& f, int w, int h)
{
	ImDrawList* d = ImGui::GetBackgroundDrawList();
	const Camera& c = hd_camera();
	for (const Label& l : f.battle->labels) {
		float u, v, far_;
		if (!camera_project(c, l.x, l.y, 0, u, v, far_)) continue;
		const float size = s_text ? roundf(std::clamp(17.f * h / 996 * c.dist / far_, 13.f, 64.f)) : std::clamp(15.f * h / 996 * c.dist / far_, 11.f, 60.f);
		const float X = floorf(u * w), Y = floorf(v * h);
		char t[16];
		sprintf_s(t, "%d", l.n);
		ImFont* font = cfg.truetype && s_serif ? s_serif : s_numbers ? s_numbers : ImGui::GetFont();
		const ImVec2 e = font->CalcTextSizeA(size, 1e9f, 0, t);
		const float a = std::max(floorf(e.x / 2 + size * .4f), size * .95f), b = floorf(size * .56f), k = std::max(size / 14, 1.f);
		bool seen = true;
		for (int i = 0; i < 4 && seen; i++) seen = picture_is_map((X + (i & 1 ? a : -a)) / w, (Y + (i & 2 ? b : -b)) / h);
		if (!seen) continue;
		const ImU32 col = (l.col & 0xffffff) | 0xe0000000;
		d->AddRectFilled(ImVec2(X - a - k, Y - b - k), ImVec2(X + a + k, Y + b + 4 * k), IM_COL32(0, 0, 0, 150), 4 * k);
		d->AddRectFilledMultiColor(ImVec2(X - a, Y - b), ImVec2(X + a, Y + b), col, col, (col >> 1 & 0x7f7f7f) | 0xe0000000, (col >> 1 & 0x7f7f7f) | 0xe0000000);
		d->AddRect(ImVec2(X - a, Y - b), ImVec2(X + a, Y + b), IM_COL32(236, 214, 140, 230), 2 * k, 0, k);
		d->AddRectFilled(ImVec2(X - a, Y + b + k), ImVec2(X - a + 2 * a * l.hp, Y + b + 3 * k), l.hp > .5f ? IM_COL32(110, 220, 70, 255) : l.hp > .25f ? IM_COL32(235, 190, 50, 255) : IM_COL32(230, 70, 50, 255));
		d->AddText(font, size, ImVec2(floorf(X - e.x / 2) + k, floorf(Y - e.y / 2) + k), IM_COL32(0, 0, 0, 200), t);
		d->AddText(font, size, ImVec2(floorf(X - e.x / 2), floorf(Y - e.y / 2)), IM_COL32(255, 252, 240, 255), t);
	}
}

// The labels of a mod: as large as the game's picture is, over their things wherever the camera has them, the nearest on top.
// Where two would cover each other the one further away moves up.
static void tags(const World& f, float k)
{
	static std::shared_ptr<const Tags> up;
	static GLuint tex;
	const Tags& t = *f.tags;
	if (up != f.tags) {
		up = f.tags;
		glDeleteTextures(1, &tex), glCreateTextures(GL_TEXTURE_2D, 1, &tex);
		glTextureStorage2D(tex, 1, GL_RGB8, TAGS_W, t.h);
		glTextureSubImage2D(tex, 0, 0, 0, TAGS_W, t.h, GL_BGRA, GL_UNSIGNED_BYTE, t.px.data());
		glTextureParameteri(tex, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTextureParameteri(tex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}
	const Camera& c = hd_camera();
	const ImVec2 a(f.rx * k, f.ry * k), b((f.rx + f.rw) * k, (f.ry + f.rh) * k);
	struct Box { float x, y, w, h, far_; int pic; };
	std::vector<Box> all;
	for (const Tag& g : t.at) {
		float u, v, far_;
		if (!camera_project(c, g.ax, g.ay, land_height(f.map->land[f.z], g.ax, g.ay), u, v, far_)) continue;
		const float p = .5f / (tanf(c.fov / 2) * far_), W = t.pic[g.pic].w * k, H = t.pic[g.pic].h * k; // (a thing's picture stands there: camera_on_thing)
		u += (g.x - g.ax) * p / c.aspect, v -= (g.ay - g.y) * thing_height() * p;
		all.push_back({ a.x + u * (b.x - a.x) - W / 2, a.y + v * (b.y - a.y) - H / 2, W, H, far_, g.pic });
	}
	std::stable_sort(all.begin(), all.end(), [](const Box& p, const Box& q) { return p.far_ < q.far_; });
	for (size_t i = 1; i < all.size(); i++) {
		Box& o = all[i];
		const float y = o.y;
		for (size_t j = 0; j < i; j++)
			if (const Box& q = all[j]; o.x < q.x + q.w + k && q.x < o.x + o.w + k && o.y < q.y + q.h + k && q.y < o.y + o.h + k) o.y = q.y - o.h - 2 * k, j = (size_t)-1;
		if (y - o.y > 2.2f * o.h) o.y = y; // (too many)
	}
	ImDrawList* d = ImGui::GetBackgroundDrawList();
	d->PushClipRect(a, b);
	for (size_t i = all.size(); i--;) {
		const Box& o = all[i];
		const float x = roundf(o.x), y = roundf(o.y), e = 3 * k;
		if (x >= b.x || y >= b.y || x + o.w <= a.x || y + o.h <= a.y) continue;
		bool seen = true; // (no window over it)
		for (int n = 0; n < 4 && seen; n++) seen = picture_is_map(std::clamp(n & 1 ? x + o.w : x, a.x + 1, b.x - 2) / ImGui::GetIO().DisplaySize.x, std::clamp(n & 2 ? y + o.h : y, a.y + 1, b.y - 2) / ImGui::GetIO().DisplaySize.y);
		if (!seen) continue;
		d->AddRectFilled(ImVec2(x + e, y + o.h), ImVec2(x + o.w + e, y + o.h + e), IM_COL32(0, 0, 0, 110));
		d->AddRectFilled(ImVec2(x + o.w, y + e), ImVec2(x + o.w + e, y + o.h), IM_COL32(0, 0, 0, 110));
		const TagPic& p = t.pic[o.pic];
		d->AddImage((ImTextureID)(intptr_t)tex, ImVec2(x, y), ImVec2(x + o.w, y + o.h), ImVec2(0, (float)p.y / t.h), ImVec2((float)p.w / TAGS_W, (float)(p.y + p.h) / t.h));
	}
	d->PopClipRect();
}

void menu_frame(int w, int h, float fps, const World* on, float k) // (the renderer's thread) into the bound framebuffer
{

	if (rt_dlss5_came()) { // the player said yes to it: on, with what it needs
		cfg.dlss5 = 1;
		if (!cfg.dlss) cfg.dlss = 1;
		if (cfg.upscaler == 2) cfg.upscaler = 0;
		if (!g_menu) config_save();
	}
	const bool fight = on && on->battle && !on->battle->labels.empty(), named = on && !on->battle && on->tags;
	if (!g_menu && !fight && !named && !lettering_visible()) return;
	std::lock_guard<std::mutex> l(s_mx);
	const float scale = std::clamp(h / 1080.f, 1.f, 4.f);
	const bool resize = !s_ready || scale != s_ui || s_text != cfg.ui_text;
	if (!s_ready) {
		ImGui::CreateContext();
		ImGui::GetIO().IniFilename = nullptr;
		ImGui::GetIO().BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
		fonts(scale);
		ImGui_ImplOpenGL3_Init("#version 460 core");
		s_ready = true;
	} else if (resize) fonts(scale);
	ImGuiIO& io = ImGui::GetIO();
	io.DisplaySize = ImVec2((float)w, (float)h);
	static LARGE_INTEGER last;
	LARGE_INTEGER q, hz;
	QueryPerformanceCounter(&q), QueryPerformanceFrequency(&hz);
	io.DeltaTime = std::clamp(float(q.QuadPart - last.QuadPart) / hz.QuadPart, 1e-4f, .2f);
	last = q;
	if (!g_test && g_hwnd) GetCursorPos(&s_mouse), ScreenToClient(g_hwnd, &s_mouse), s_mouse.x -= g_out_x, s_mouse.y -= g_out_y; // (the game looks at its messages 16 times a second)
	io.AddMousePosEvent((float)s_mouse.x, (float)s_mouse.y);
	ImGui_ImplOpenGL3_NewFrame();
	ImGui::NewFrame();
	lettering_draw(w,h);
	if (fight) labels(*on, w, h);
	if (named) tags(*on, k);
	if (!g_menu) { ImGui::Render(), ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); return; }
	const int oldMode = cfg.window_mode;
	ImGui::SetNextWindowPos(ImVec2(w * .5f, h * .5f), resize ? ImGuiCond_Always : ImGuiCond_Appearing, ImVec2(.5f, .5f));
	bool open = true;
	if (ImGui::Begin("Heroes3D", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize)) {
		ImGui::TextDisabled(g_polish ? pl::instructions : "%.0f fps   Ctrl+O or Esc closes   Ctrl+Shift+O: HD on/off   F4: full screen", fps);
		ImGui::TextDisabled("%s", g_polish ? pl::status(rt_status()) : rt_status());
		static Config previous;
        static bool undo = false;
        const char* names[] = {"Classic", "Classic HD", "Remastered", "Cinematic", "Ultra"};
        const char* polish[] = {u8"Klasyczny", u8"Klasyczny HD", u8"Odświeżony", u8"Filmowy", u8"Ultra"};
        ImGui::SetNextItemWidth(220*s_ui);
        if (ImGui::BeginCombo("##profiles", g_polish ? u8"Wybierz profil grafiki" : "Choose graphics preset")) {
            for (int i=0;i<5;i++) if (ImGui::Selectable(g_polish ? polish[i] : names[i])) {
                previous = cfg;
                undo = true;
                graphicsPreset(cfg,i);
            }
            ImGui::EndCombo();
        }
        if (undo) {
            ImGui::SameLine();
            if (ImGui::Button(g_polish ? u8"Cofnij profil" : "Undo preset")) {
                int window = cfg.window_mode;
                cfg = previous;
                cfg.window_mode = window;
                undo = false;
            }
        }
        if (const int which = rt_offer()) {
			if (ImGui::Button(which == 1 ? (g_polish ? u8"Pobierz NVIDIA DLSS (56 MB)" : "Get NVIDIA DLSS (56 MB)") : (g_polish ? u8"Pobierz AMD FSR (55 MB)" : "Get AMD FSR (55 MB)"))) rt_get(which);
			ImGui::SameLine();
			ImGui::TextDisabled(which == 1 ? (g_polish ? u8"Ostrzejszy obraz i większa wydajność. Pobieranie z GitHub na licencji NVIDIA." : "Sharper and faster. Once, from NVIDIA's GitHub page, under NVIDIA's licence") : (g_polish ? u8"Większa wydajność. Pobieranie z GitHub na licencji AMD." : "Faster. Once, from AMD's GitHub page, under AMD's licence"));
		}
		auto add_dlss5 = [] {
			if (!rt_no_dlss5()) return;
			if (ImGui::Button((g_polish ? u8"Dodaj plik DLSS 5..." : "Add DLSS 5 file..."))) rt_get(3);
			ImGui::SameLine();
			ImGui::TextDisabled((g_polish ? u8"Wskaż własny plik nvngx_dlssnr.dll. NVIDIA nie udostępnia go do pobrania." : "Your own nvngx_dlssnr.dll: NVIDIA offers no download"));
		};
		ImGui::PushItemWidth(320 * s_ui);
		if (ImGui::BeginTabBar("tabs")) {
			bool tab = false;
			for (int i = 0; i < N_OPTS; i++) {
				const Opt o = g_polish ? pl::translate(OPTS[i]) : OPTS[i];
				if (!o.key) {
					if (tab) ImGui::EndTabItem();
					tab = ImGui::BeginTabItem(o.label);
					if (tab && !strcmp(o.label, "DLSS 5")) add_dlss5();
					continue;
				}
				if (!tab) continue;
				ImGui::PushID(i); // (some labels are there twice)
				if (o.items) ImGui::Combo(o.label, &(cfg.*o.i), o.items);
				else if (o.i && o.lo == 0 && o.hi == 1) {
					bool b = cfg.*o.i != 0;
					if (ImGui::Checkbox(o.label, &b)) cfg.*o.i = b;
				} else if (o.i) ImGui::SliderInt(o.label, &(cfg.*o.i), (int)o.lo, (int)o.hi, "%d", ImGuiSliderFlags_AlwaysClamp);
				else ImGui::SliderFloat(o.label, &(cfg.*o.f), o.lo, o.hi, o.hi >= 20 ? "%.0f" : "%.2f", ImGuiSliderFlags_AlwaysClamp);
				if (o.help && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) ImGui::SetTooltip("%s", o.help);
				if (o.i == &Config::era_hd && bool(cfg.era_hd) != era_loaded()) {
					ImGui::SameLine();
					ImGui::TextDisabled("%s", era_failed() ? (g_polish ? pl::no_pack : "Missing or invalid era_hd.pack")
						: (g_polish ? pl::restart : "Restart game to apply"));
				}
				ImGui::PopID();
				if (o.i == &Config::dlss5) add_dlss5();
			}
			if (tab) ImGui::EndTabItem();
			ImGui::EndTabBar();
		}
		ImGui::PopItemWidth();
		ImGui::Separator();
		if (ImGui::Button(g_polish ? pl::defaults : "Defaults")) {
			cfg = Config();
		}
		ImGui::SameLine();
		if (ImGui::Button(g_polish ? pl::close : "Close")) open = false;
		ImGui::SameLine();
		ImGui::TextDisabled("%s", g_polish ? pl::save : "Saved when closed");
	}
	ImGui::End();
	if (cfg.window_mode != oldMode) request_window_mode();
	if (!open) menu_open(false);
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
