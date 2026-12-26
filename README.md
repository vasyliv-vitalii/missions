# Місії Arma Reforger

Бібліотека місій. Кожна місія лежить в окремій папці й відкривається в Workbench через свій `addon.gproj`.

| Папка | Карта | Режим | Залежності |
|---|---|---|---|
| [battle of radio](battle%20of%20radio/) | Everon, Wolf Hill | US (36) підриває радіовежу, USSR (34) обороняє, 60 хв | EchoLobby, SFD EchoLobby Fixes |

## Як додати місію

1. Допишіть у `.gitignore` рядок `!/Назва папки/`.
2. Додайте місію в таблицю вище.
3. Виконайте `git add .`, `git commit -m "Додано місію"` та `git push`.
