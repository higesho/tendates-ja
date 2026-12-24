cd "$(dirname "$0")/.." && cmd //c "src\\build.bat $1" 2>&1 | iconv -f cp932 -t utf-8 -c | grep -iE 'error|warning|unresolved' ; ls -la build/$( [ "$1" = test ] && echo test/ )version.dll
