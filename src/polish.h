// Polish strings use UTF-8 for ImGui. The game itself uses Windows-1250.
#pragma once
#include "config.h"
#include <cstring>
#include <string>

namespace pl {
struct Translation {
	const char* id;
	const char* label;
	const char* help = nullptr;
	const char* items = nullptr;
};
constexpr const char* animation = u8"Wył.\0" "2x\0" "4x\0" u8"Adaptacyjna\0";
constexpr Translation text[] = {
	{"Picture", u8"Obraz"},
	{"on", u8"Obraz HD", u8"Wyłącz, aby wrócić do oryginalnego widoku 2D. Skrót Ctrl+Shift+O."},
	{"window_mode", u8"Tryb wyświetlania", u8"F4 przełącza tryb okna. Okno bez ramek używa rozdzielczości pulpitu.", u8"Według ustawień HD Mod\0W oknie\0Bez ramek\0Bez ramek z paskiem zadań\0"},
	{"ui_text", u8"Wyraźniejszy tekst", u8"Poprawia skalowanie interfejsu oraz czytelność ustawień i liczebności oddziałów."},
	{"era_hd", u8"Grafika ERA HD", u8"Używa pasujących grafik z pliku era_hd.pack. Uruchom grę ponownie, aby zastosować zmiany."},
	{"era_4x", u8"ERA HD 4x - stworzenia i budynki", u8"Wymaga grafiki ERA HD i pliku era_4x.pack. Po zmianie uruchom grę ponownie."},
	{"truetype", u8"Czcionki TrueType", u8"Wyświetla tekst czcionką Georgia w rozdzielczości ekranu. Napisy na ilustracjach pozostają bez zmian."},
	{"animation_interp", u8"Animacje świata", u8"Wygładza ruch na mapie, animacje budynków i efekty bitewne. Tempo gry pozostaje bez zmian.", animation},
	{"vsync", u8"Synchronizacja pionowa"},
	{"render_scale", u8"Rozdzielczość 3D", u8"Względem rozmiaru okna."},
	{"dlss", u8"NVIDIA DLSS", u8"Wymaga karty RTX.", u8"Wył.\0DLAA\0Jakość\0Zrównoważony\0Wydajność\0Maksymalna wydajność\0"},
	{"dlss5", u8"Renderowanie neuronowe DLSS 5", u8"Nieoficjalna funkcja. Wymaga pliku nvngx_dlssnr.dll w folderze gry."},
	{"taa", u8"Wygładzanie krawędzi (TAA)", u8"Działa, gdy DLSS jest wyłączone lub niedostępne."},
	{"sharpen", u8"Wyostrzanie"},
	{"smooth", u8"Płynny ruch", u8"Wygładza przewijanie i ruch na mapie przygody oraz na polu bitwy."},
	{"Camera", u8"Kamera"},
	{"pitch", u8"Kąt nachylenia", u8"W stopniach w dół od poziomu."},
	{"fov", u8"Pole widzenia", u8"Większa wartość wzmacnia efekt perspektywy."},
	{"zoom", u8"Przybliżenie", u8"Użyj kółka myszy nad mapą."},
	{"tall", u8"Wysokość obiektów", u8"Wartość 1 zachowuje oryginalne proporcje."},
	{"Battles", u8"Bitwy"},
	{"battle", u8"Bitwy w 3D", u8"Wyłącz, aby przywrócić oryginalny widok bitwy."},
	{"mod_fields", u8"Pola bitew z modów", u8"Zachowuje oryginalne tło pola bitwy z moda. Po wyłączeniu gra dorysowuje otoczenie."},
	{"creature_interp", u8"Animacje stworzeń", u8"Dodaje klatki pośrednie bez przyspieszania walki. Tryb adaptacyjny dopasowuje ich liczbę do wydajności.", animation},
	{"battle_pitch", u8"Kąt kamery", u8"Środkowy przycisk myszy obraca widok. Kliknij go dwukrotnie, aby przywrócić widok. Kółko zmienia przybliżenie."},
	{"battle_fov", u8"Pole widzenia"},
	{"battle_zoom", u8"Przybliżenie"},
	{"battle_tall", u8"Wysokość obiektów", u8"Wartość 1 zachowuje proporcje stworzeń, bohaterów i przeszkód."},
	{"battle_hexes", u8"Podświetlenie pól", u8"Jasność siatki i pól w zasięgu ruchu."},
	{"battle_grass", u8"Trawa"},
	{"Towns", u8"Miasta"},
	{"town", u8"Miasta w 3D", u8"Wyłącz, aby przywrócić oryginalny widok miasta."},
	{"town_sway", u8"Powolny ruch kamery", u8"Przy wartości 0 kamera pozostaje nieruchoma."},
	{"town_follow", u8"Podążanie za kursorem", u8"Ustaw 0, aby wyłączyć."},
	{"town_light", u8"Oświetlenie miasta", nullptr, u8"Cykl tygodniowy\0Dzień\0Wieczór\0"},
	{"town_dusk", u8"Zmierzch", u8"Stopień zaciemnienia miasta w ostatnich dwóch dniach tygodnia. Ustaw 0, aby zawsze był dzień."},
	{"town_sun", u8"Kierunek światła", u8"Obrót w stopniach względem oryginalnego oświetlenia miasta."},
	{"town_life", u8"Ptaki, śnieg i iskry"},
	{"town_smoke", u8"Dym i mgła"},
	{"Ray tracing", u8"Śledzenie promieni"},
	{"rt", u8"Śledzenie promieni", u8"Wymaga karty obsługującej DirectX Raytracing."},
	{"rt_shadows", u8"Cienie słoneczne RT"},
	{"rt_ao", u8"Okluzja otoczenia RT"},
	{"rt_gi", u8"Światło odbite"},
	{"rt_reflections", u8"Odbicia w wodzie"},
	{"rt_ao_radius", u8"Zasięg okluzji"},
	{"rt_rays", u8"Promienie na piksel"},
	{"rt_scale", u8"Rozdzielczość śledzenia"},
	{"DLSS 5", u8"DLSS 5"},
	{"nr_stability", u8"Redukcja migotania", u8"Stabilizuje szczegóły nieruchomych powierzchni. Ustaw 0, aby wyłączyć filtr."},
	{"nr_strength", u8"Siła efektu"},
	{"nr_colour", u8"Kolor", u8"Wpływ modelu na kolory. Przy wartości 0 zmieniają się tylko szczegóły."},
	{"nr_guard", u8"Limit rozjaśniania"},
	{"nr_style", u8"Styl", nullptr, u8"Domyślny\0Naturalny\0Filmowy\0"},
	{"nr_preset", u8"Wariant modelu"},
	{"nr_intensity", u8"Intensywność"},
	{"nr_structure", u8"Struktura"},
	{"nr_tone", u8"Tonacja"},
	{"nr_scale", u8"Rozdzielczość modelu (%)"},
	{"Light and shadow", u8"Światło i cień"},
	{"sun", u8"Światło słoneczne", u8"Przy wartości 0 panuje noc. Świecą tylko ogień, magia i lampy."},
	{"sky", u8"Światło nieba", u8"Rozjaśnia zacienione miejsca i nocne niebo."},
	{"sun_elevation", u8"Wysokość słońca"},
	{"sun_azimuth", u8"Kierunek słońca", u8"Zgodnie z ruchem wskazówek zegara od góry mapy."},
	{"shadows", u8"Cienie słoneczne", nullptr, u8"Wył.\0Średnie\0Wysokie\0"},
	{"shadow_strength", u8"Intensywność cieni"},
	{"shadow_softness", u8"Miękkość cieni"},
	{"contact", u8"Cienie kontaktowe", u8"W miejscach styku obiektów z podłożem."},
	{"ao", u8"Okluzja otoczenia"},
	{"ao_radius", u8"Promień okluzji"},
	{"lights", u8"Blask ognia i magii"},
	{"relief", u8"Wypukłość obiektów"},
	{"Ground and water", u8"Teren i woda"},
	{"detail", u8"Szczegóły terenu"},
	{"wave_height", u8"Fale"},
	{"foam", u8"Piana"},
	{"water_clarity", u8"Przejrzystość wody"},
	{"mirror", u8"Wyrazistość odbić", u8"Określa, jak wyraźnie widać odbicia obiektów w wodzie."},
	{"Atmosphere", u8"Atmosfera"},
	{"exposure", u8"Ekspozycja"},
	{"contrast", u8"Kontrast"},
	{"saturation", u8"Nasycenie"},
	{"bloom", u8"Poświata"},
	{"shafts", u8"Promienie słońca"},
	{"map_mist", u8"Wędrująca mgła przy ziemi"},
	{"haze", u8"Zamglenie"},
	{"upscaler", u8"Skalowanie obrazu", u8"Tryb automatyczny wybiera DLSS, jeśli jest dostępny, a w przeciwnym razie FSR.", u8"Automatycznie\0NVIDIA DLSS\0AMD FSR\0"},
 {"volcano", u8"Dym wulkaniczny", u8"Gęstość dymu. Ustaw 0, aby użyć oryginalnej grafiki."},
 {"volcano_height", u8"Wysokość słupa dymu"},
 {"volcano_width", u8"Szerokość słupa dymu"},
 {"volcano_puffs", u8"Kłęby dymu", u8"Przy wartości 0 dym unosi się równym słupem. Wyższe wartości tworzą wyraźniejsze kłęby."},
 {"volcano_speed", u8"Prędkość unoszenia się dymu"},
 {"volcano_wind", u8"Siła wiatru"},
 {"volcano_glow", u8"Blask kraterów"},
	{"map_border", u8"Obramowanie mapy", nullptr, u8"Kamień i złoto\0Orzech i mosiądz\0Złocone ornamenty\0Marmur i srebro\0"},
 {"fog_smoke", u8"Mgła wojny", "Ctrl+Shift+F", u8"Czerń\0Chmury\0Gwiaździste niebo\0"},
	{"star_density", u8"Gęstość gwiazd", u8"Tylko dla gwiaździstego nieba. 0 ukrywa wszystkie gwiazdy, a 1 pokazuje wszystkie."},
	{"star_brightness", u8"Jasność gwiazd"},
	{"star_twinkle", u8"Migotanie gwiazd", u8"Ustaw 0, aby gwiazdy świeciły jednostajnie."},
	{"star_motion", u8"Ruch gwiazd", u8"Ustaw 0, aby gwiazdy pozostały nieruchome."},
	{"cloud_height", u8"Wysokość mgły wojny"},
	{"cloud_light", u8"Jasność mgły wojny"},
	{"cloud_speed", u8"Ruch mgły wojny"},
	{"week", u8"Pora dnia zależna od dnia tygodnia", u8"Od poranka pierwszego dnia do wieczora siódmego dnia."},
	{"dof", u8"Głębia ostrości"},
};

inline Opt translate(Opt o)
{
	for (const auto& t : text) if (!strcmp(o.key ? o.key : o.label, t.id)) {
		o.label = t.label, o.help = t.help, o.items = t.items;
		break;
	}
	return o;
}

inline const char* status(const char* s)
{
	if (!strcmp(s, "Off")) return u8"Wyłączono";
	if (!strcmp(s, "Starting...")) return u8"Uruchamianie...";
	if (!strcmp(s, "DLSS ready")) return u8"DLSS gotowe";
	if (!strcmp(s, "DLSS 5 loaded")) return u8"Załadowano DLSS 5";
	constexpr char prefix[] = "DLSS 5 running (model at ";
	if (!strncmp(s, prefix, sizeof(prefix)-1)) {
		static thread_local std::string line;
		line = std::string(u8"DLSS 5 działa (model ") + (s + sizeof(prefix)-1);
		return line.c_str();
	}
	return s; // preserve unrecognized driver diagnostics
}
constexpr auto instructions = u8"%.0f kl./s    Ctrl+O lub Esc zamyka menu    Ctrl+Shift+O przełącza HD    F4 pełny ekran";
constexpr auto restart = u8"Uruchom grę ponownie", no_pack = u8"Brak lub błąd pliku era_hd.pack";
constexpr auto defaults = u8"Domyślne", close = u8"Zamknij", save = u8"Ustawienia zapiszą się po zamknięciu";
}
