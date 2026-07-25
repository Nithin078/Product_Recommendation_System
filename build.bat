@echo off
setlocal
gcc -std=c11 -Wall -Wextra -Iinclude -o recommend.exe ^
  src/main.c src/common.c src/list.c src/hash_table.c src/graph.c src/heap.c ^
  src/product.c src/user.c src/store.c src/recommender.c src/cli.c -lm
if %ERRORLEVEL% neq 0 (
  echo Build failed.
  exit /b 1
)
echo Build OK: recommend.exe
endlocal
