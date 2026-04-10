#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>

#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"
#define CYAN    "\033[36m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define WHITE   "\033[97m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define MAGENTA "\033[35m"

typedef struct {
    char  *data;
    size_t size;
} Buffer;

static size_t write_cb(void *ptr, size_t sz, size_t nmemb, void *userdata)
{
    Buffer *buf = userdata;
    size_t  n   = sz * nmemb;
    char   *tmp = realloc(buf->data, buf->size + n + 1);
    if (!tmp) return 0;
    buf->data = tmp;
    memcpy(buf->data + buf->size, ptr, n);
    buf->size          += n;
    buf->data[buf->size] = '\0';
    return n;
}

static char *http_get(const char *url)
{
    CURL   *curl = curl_easy_init();
    Buffer  buf  = {0};
    if (!curl) return NULL;

    curl_easy_setopt(curl, CURLOPT_URL,           url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,     &buf);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,       10L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT,     "weatherfetch/1.0");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        free(buf.data);
        return NULL;
    }
    return buf.data;
}

typedef struct { int code; const char *desc; const char *art_key; } WMOEntry;

static const WMOEntry WMO_TABLE[] = {
    {  0, "Clear sky",            "sunny"    },
    {  1, "Mainly clear",         "sunny"    },
    {  2, "Partly cloudy",        "partly"   },
    {  3, "Overcast",             "cloudy"   },
    { 45, "Fog",                  "fog"      },
    { 48, "Icy fog",              "fog"      },
    { 51, "Light drizzle",        "rain"     },
    { 53, "Drizzle",              "rain"     },
    { 55, "Heavy drizzle",        "rain"     },
    { 61, "Light rain",           "rain"     },
    { 63, "Rain",                 "rain"     },
    { 65, "Heavy rain",           "rain"     },
    { 71, "Light snow",           "snow"     },
    { 73, "Snow",                 "snow"     },
    { 75, "Heavy snow",           "snow"     },
    { 77, "Snow grains",          "snow"     },
    { 80, "Rain showers",         "rain"     },
    { 81, "Showers",              "rain"     },
    { 82, "Violent showers",      "rain"     },
    { 85, "Snow showers",         "snow"     },
    { 86, "Heavy snow showers",   "snow"     },
    { 95, "Thunderstorm",         "thunder"  },
    { 96, "Thunderstorm w/ hail", "thunder"  },
    { 99, "Thunderstorm w/ hail", "thunder"  },
    { -1, NULL, NULL }
};

static void wmo_lookup(int code, const char **desc, const char **art_key)
{
    for (int i = 0; WMO_TABLE[i].desc; i++) {
        if (WMO_TABLE[i].code == code) {
            *desc    = WMO_TABLE[i].desc;
            *art_key = WMO_TABLE[i].art_key;
            return;
        }
    }
    *desc    = "Unknown";
    *art_key = "cloudy";
}

#define ART_LINES 8
#define ART_WIDTH 22

typedef struct { const char *colour; const char *lines[ART_LINES]; } Art;

static const Art ART_SUNNY = {
    YELLOW,
    {
        "      \\  |  /      ",
        "       \\ | /       ",
        "  .---(     )---.  ",
        " (    `-----'    ) ",
        "  `---(     )---'  ",
        "       / | \\       ",
        "      /  |  \\      ",
        "                   ",
    }
};

static const Art ART_PARTLY = {
    YELLOW,
    {
        "   \\  |  /         ",
        "    \\.   /         ",
        " .--(   )--.       ",
        "(  `-----'  )      ",
        " `----------'      ",
        "    .--.           ",
        " .-(    )-.        ",
        "(___________)      ",
    }
};

static const Art ART_CLOUDY = {
    WHITE,
    {
        "                   ",
        "     .-------.     ",
        "  .-(         )-.  ",
        " (   `--.--.-'   ) ",
        "  `--(       )--'  ",
        "      `-----'      ",
        "                   ",
        "                   ",
    }
};

static const Art ART_RAIN = {
    BLUE,
    {
        "    .-------.      ",
        " .-(         )-.   ",
        "(   `--.--.-'   )  ",
        " `----(     )---'  ",
        "       `---'       ",
        "  ' ' ' ' ' ' '    ",
        "   ' ' ' ' ' '     ",
        "  ' ' ' ' ' ' '    ",
    }
};

static const Art ART_SNOW = {
    WHITE,
    {
        "    .-------.      ",
        " .-(         )-.   ",
        "(   `--.--.-'   )  ",
        " `----(     )---'  ",
        "       `---'       ",
        "  *  *  *  *  *    ",
        "   *  *  *  *      ",
        "  *  *  *  *  *    ",
    }
};

static const Art ART_THUNDER = {
    YELLOW,
    {
        "    .-------.      ",
        " .-(         )-.   ",
        "(   `--.--.-'   )  ",
        " `----(     )---'  ",
        "   ////            ",
        "     ////          ",
        "       /           ",
        "                   ",
    }
};

static const Art ART_FOG = {
    DIM,
    {
        "                   ",
        " ~~~~~~~~~~~~~~~~~~",
        "                   ",
        " ~~~~~~~~~~~~~~~~~~",
        "                   ",
        " ~~~~~~~~~~~~~~~~~~",
        "                   ",
        "                   ",
    }
};

static const Art *get_art(const char *key)
{
    if (!strcmp(key, "sunny"))   return &ART_SUNNY;
    if (!strcmp(key, "partly"))  return &ART_PARTLY;
    if (!strcmp(key, "cloudy"))  return &ART_CLOUDY;
    if (!strcmp(key, "rain"))    return &ART_RAIN;
    if (!strcmp(key, "snow"))    return &ART_SNOW;
    if (!strcmp(key, "thunder")) return &ART_THUNDER;
    if (!strcmp(key, "fog"))     return &ART_FOG;
    return &ART_CLOUDY;
}

static int geocode(const char *city, double *lat, double *lon, char *name_out, size_t name_len)
{
    char encoded[256] = {0};
    int  ei = 0;
    for (int i = 0; city[i] && ei < 250; i++) {
        if (city[i] == ' ') encoded[ei++] = '+';
        else                 encoded[ei++] = city[i];
    }

    char url[512];
    snprintf(url, sizeof(url),
        "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en&format=json",
        encoded);

    char *body = http_get(url);
    if (!body) { fputs("Geocoding request failed. Internet's gone, apparently.\n", stderr); return -1; }

    cJSON *root    = cJSON_Parse(body);
    free(body);
    if (!root) { fputs("Couldn't parse geocoding response.\n", stderr); return -1; }

    cJSON *results = cJSON_GetObjectItem(root, "results");
    if (!results || !cJSON_IsArray(results) || cJSON_GetArraySize(results) == 0) {
        fprintf(stderr, "Never heard of '%s'. Neither has Open-Meteo.\n", city);
        cJSON_Delete(root);
        return -1;
    }

    cJSON *first   = cJSON_GetArrayItem(results, 0);
    cJSON *jlat    = cJSON_GetObjectItem(first, "latitude");
    cJSON *jlon    = cJSON_GetObjectItem(first, "longitude");
    cJSON *jname   = cJSON_GetObjectItem(first, "name");
    cJSON *jcountry= cJSON_GetObjectItem(first, "country");

    *lat = jlat  ? jlat->valuedouble : 0.0;
    *lon = jlon  ? jlon->valuedouble : 0.0;

    const char *n = (jname && jname->valuestring)    ? jname->valuestring    : city;
    const char *c = (jcountry && jcountry->valuestring) ? jcountry->valuestring : "";
    snprintf(name_out, name_len, "%s, %s", n, c);

    cJSON_Delete(root);
    return 0;
}

typedef struct {
    double temp_c;
    double feels_like;
    double humidity;
    double wind_kmph;
    double wind_dir;
    double visibility_km;
    int    weather_code;
} Weather;

static const char *wind_dir_str(double deg)
{
    const char *dirs[] = {"N","NE","E","SE","S","SW","W","NW","N"};
    return dirs[(int)((deg + 22.5) / 45.0) % 8];
}

static int fetch_weather(double lat, double lon, Weather *w)
{
    char url[512];
    snprintf(url, sizeof(url),
        "https://api.open-meteo.com/v1/forecast"
        "?latitude=%.4f&longitude=%.4f"
        "&current=temperature_2m,apparent_temperature,"
        "relative_humidity_2m,wind_speed_10m,wind_direction_10m,"
        "visibility,weather_code"
        "&wind_speed_unit=kmh&forecast_days=1",
        lat, lon);

    char *body = http_get(url);
    if (!body) { fputs("Weather request failed. Typical.\n", stderr); return -1; }

    cJSON *root    = cJSON_Parse(body);
    free(body);
    if (!root) { fputs("Couldn't parse weather response.\n", stderr); return -1; }

    cJSON *current = cJSON_GetObjectItem(root, "current");
    if (!current)  { fputs("No 'current' block in response.\n", stderr); cJSON_Delete(root); return -1; }

#define GETD(field) ({ cJSON *_j = cJSON_GetObjectItem(current, field); _j ? _j->valuedouble : 0.0; })
#define GETI(field) ({ cJSON *_j = cJSON_GetObjectItem(current, field); _j ? _j->valueint    : 0;   })

    w->temp_c        = GETD("temperature_2m");
    w->feels_like    = GETD("apparent_temperature");
    w->humidity      = GETD("relative_humidity_2m");
    w->wind_kmph     = GETD("wind_speed_10m");
    w->wind_dir      = GETD("wind_direction_10m");
    w->visibility_km = GETD("visibility") / 1000.0;
    w->weather_code  = GETI("weather_code");

#undef GETD
#undef GETI

    cJSON_Delete(root);
    return 0;
}

static const char *temp_colour(double t)
{
    if (t <= 0)  return BLUE;
    if (t <= 10) return CYAN;
    if (t <= 20) return GREEN;
    if (t <= 30) return YELLOW;
    return RED;
}

static void render(const char *location, const Weather *w)
{
    const char *desc, *art_key;
    wmo_lookup(w->weather_code, &desc, &art_key);
    const Art *art = get_art(art_key);

    char info[ART_LINES][256];
    int  ni = 0;

    snprintf(info[ni++], 256,
        BOLD CYAN "Weather @ %s" RESET, location);
    snprintf(info[ni++], 256,
        CYAN "────────────────────────────" RESET);
    snprintf(info[ni++], 256,
        BOLD "Condition:  " RESET "%s", desc);
    snprintf(info[ni++], 256,
        BOLD "Temp:       " RESET "%s%.1f°C" RESET
        DIM "  (feels %.1f°C)" RESET,
        temp_colour(w->temp_c), w->temp_c, w->feels_like);
    snprintf(info[ni++], 256,
        BOLD "Humidity:   " RESET "%s%.0f%%" RESET,
        w->humidity > 80 ? BLUE : WHITE, w->humidity);
    snprintf(info[ni++], 256,
        BOLD "Wind:       " RESET "%.0f km/h %s",
        w->wind_kmph, wind_dir_str(w->wind_dir));
    snprintf(info[ni++], 256,
        BOLD "Visibility: " RESET "%.1f km", w->visibility_km);
    snprintf(info[ni++], 128, " ");

    for (int i = 0; i < ART_LINES; i++) {
        printf("  %s%-20s%s  %s\n",
            art->colour,
            art->lines[i],
            RESET,
            i < ni ? info[i] : "");
    }
    printf("\n");
}

static void usage(const char *prog)
{
    fprintf(stderr,
        "Usage: %s [OPTIONS] <city>\n\n"
        "Options:\n"
        "  -h, --help     Show this help\n"
        "  -v, --version  Show version\n\n"
        "Example:\n"
        "  %s London\n"
        "  %s \"New York\"\n"
        "  %s Singapore\n",
        prog, prog, prog, prog);
}

int main(int argc, char *argv[])
{
    if (argc < 2) { usage(argv[0]); return 1; }

    if (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))    { usage(argv[0]); return 0; }
    if (!strcmp(argv[1], "-v") || !strcmp(argv[1], "--version")) { puts("weatherfetch 1.0"); return 0; }

    /* join remaining args as city name */
    char city[256] = {0};
    for (int i = 1; i < argc; i++) {
        if (i > 1) strncat(city, " ", sizeof(city) - strlen(city) - 1);
        strncat(city, argv[i], sizeof(city) - strlen(city) - 1);
    }

    curl_global_init(CURL_GLOBAL_DEFAULT);

    double lat, lon;
    char   location[128];
    if (geocode(city, &lat, &lon, location, sizeof(location)) != 0) {
        curl_global_cleanup();
        return 1;
    }

    Weather w = {0};
    if (fetch_weather(lat, lon, &w) != 0) {
        curl_global_cleanup();
        return 1;
    }

    render(location, &w);
    curl_global_cleanup();
    return 0;
}
