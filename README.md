# tessera-solcast

A Tessera plugin to show Solcast PV forecast info on your ESP32 display.

**[Deutsche Anleitung](README.de.md)** · **[Changelog](CHANGELOG.md)**

The tile shows hourly power for a local calendar day or daily energy for one to seven days. Tap a bar to see its values for 15 seconds. Each tile has independent settings. The plugin requires a Tessera screen with PSRAM and the Solcast PV Forecast integration for Home Assistant.

## Editor preview on this test branch

The editor can draw hourly and daily charts with labelled sample data. The screen still uses the configured demo switch. A GitHub link alone does not install a preview module. For the tested add-on version, use the Actions artifacts described in [VORSCHAU.md](VORSCHAU.md) (German).

## Set up

1. Confirm that Home Assistant provides solcast_solar.query_forecast_data with 30-minute intervals. Keep a working backup of your screen configuration and firmware.
2. In Tessera, use Plugins → Add with a link and enter https://github.com/docpayce/tessera-solcast. A repository without a release is a test of the default branch. For local testing, copy the plugin files to /config/tessera-plugins/solcast_24h/ so that tessera-plugin.yaml sits directly in that folder. Use one source at a time.
3. Add the plugin to your screen, build the firmware and update it. After replacing a local copy, use Build again on the screen's Plugins tab. In Layout, add PV forecast. Try four by three cells or a full page.
4. Save the layout and send it to the screen. Changing tile options does not require another firmware build.

## Tile settings

| Setting | Behaviour |
| --- | --- |
| First day | Today, tomorrow or switch automatically at a local hour and minute. Automatic mode defaults to 18:00. At midnight the day previously called tomorrow becomes today. |
| Hourly power | Average two half-hour estimates. Show daylight rounded outwards or a fixed range with an exclusive end. The total is always the full day's energy. |
| Daily energy | Integrate the half-hour power estimates for each of 1–7 days starting on the chosen day. Missing days appear as gaps. |
| Uncertainty | Optional full-width translucent layer. Averaged hourly and integrated daily P10 and P90 values illustrate a range. They are not independently estimated daily quantiles. |
| Colours | Blue bars and green selection by default. Choose blue, green, yellow, orange, red, purple or teal. The range can follow each bar or use a separate colour. |
| Corner radius | 0–24 display pixels, default 2. A value of 0 makes square corners. |
| Demo | Synthetic values for layout testing. Turn off to load live forecasts. |

The display uses local time, including clock changes. The daylight window uses [NOAA solar equations](https://gml.noaa.gov/grad/solcalc/solareqns.PDF) and the configured Home Assistant zone, defaulting to zone.home. Select a zone in the display's time zone. Without coordinates the chart covers the entire day.

## Privacy and data

The tile queries cached Home Assistant forecasts using solcast_solar.query_forecast_data. It does not force Solcast downloads or need a separate API key. Visible tiles share the day cache. The zone coordinates are used locally on the display. Data refreshes every 15 minutes while visible. Automatic mode may preload one additional day a minute before the switch.

## Status

Beta. Calculation tests and an ESP32-P4 cross-compile with interface stubs have passed. A full Tessera firmware build and device validation are pending. See [Tessera's testing guide](https://github.com/MaxGramser/tessera-plugins/blob/main/docs/TESTING.md).
