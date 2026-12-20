#!/usr/bin/env sh
set -eu
cd "$(dirname "$0")/.."

test_tmp=$(mktemp -d)
trap 'rm -rf "$test_tmp"' EXIT HUP INT TERM
api_url='https://api.open-meteo.com/v1/forecast?latitude=47.838000&longitude=35.139000&current=temperature_2m,apparent_temperature,weather_code,is_day&hourly=temperature_2m,weather_code,is_day,precipitation_probability&daily=temperature_2m_min,temperature_2m_max&forecast_hours=7&forecast_days=1&timezone=auto&timeformat=unixtime&temperature_unit=celsius'

date -u '+Fetched at %Y-%m-%dT%H:%M:%SZ'
curl --fail --silent --show-error --max-time 15 "$api_url" -o "$test_tmp/forecast.json"
json_c_includedir=$(pkg-config --variable=includedir json-c)
json_c_libs=$(pkg-config --libs json-c)
${CXX:-c++} -std=c++11 -Wall -Wextra -Werror -pedantic -isystem "$json_c_includedir" -Iinclude tests/openmeteo_live_test.cpp -o "$test_tmp/live_openmeteo_test" $json_c_libs
"$test_tmp/live_openmeteo_test" "$test_tmp/forecast.json"
