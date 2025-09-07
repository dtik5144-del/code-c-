#!/bin/bash

# Aller dans le dossier du projet (optionnel si tu lances déjà depuis ce dossier)
cd "C:\Users\bronn\Desktop\graphique c++" || exit
#!/bin/bash

echo "Compilation en cours…"

# Ajouter tous les chemins nécessaires
INCLUDE_PATHS="-I./include -I./src -I./src/indicators -I./src/charts -I./src/tools -I./src/ui -I./src/data"

g++ -std=c++17 $INCLUDE_PATHS -DUNICODE -D_UNICODE \
    src/main.cpp \
    src/charts/*.cpp \
    src/indicators/*.cpp \
    src/tools/*.cpp \
    src/ui/*.cpp \
    src/data/*.cpp \
    -lgdiplus -lwininet -lgdi32 -luser32 -lkernel32 \
    -o TradingViewClone.exe

if [ $? -eq 0 ]; then
    echo "Compilation réussie. Lancement de l'application…"
    ./TradingViewClone.exe
else
    echo "Erreur de compilation."
    exit 1
fi