# =====================================================================
# Fichier de configuration CMake pour le projet JNIDemo
# CMake est l'outil de build qui orchestre la compilation du code C++
# en bibliothèque partagée (.so) chargée par Android au runtime.
# =====================================================================

# Version minimale de CMake requise pour ce projet.
# On fixe 3.22.1 pour garantir la compatibilité avec les versions
# récentes d'Android Studio et du NDK.
cmake_minimum_required(VERSION 3.22.1)

# Nom logique du projet natif. Ce nom est utilisé en interne par CMake
# mais n'a pas d'impact direct sur le nom du fichier .so produit.
project("jnidemo")

# Déclaration de la bibliothèque partagée native.
# - "native-lib" : nom de la bibliothèque (donnera libnative-lib.so)
# - SHARED       : type dynamique, chargé à l'exécution avec dlopen()
# - native-lib.cpp : fichier source C++ contenant les fonctions JNI
add_library(
        native-lib
        SHARED
        native-lib.cpp
)

# Recherche de la bibliothèque système "log" fournie par Android.
# Elle expose __android_log_print() pour écrire dans Logcat depuis C++.
# La variable log-lib stocke le chemin absolu une fois trouvée.
find_library(
        log-lib
        log
)

# Édition des liens : on associe notre bibliothèque native à la lib log.
# Sans cela, les appels à __android_log_print produiraient une erreur
# de symbole non résolu à la compilation.
target_link_libraries(
        native-lib
        ${log-lib}
)