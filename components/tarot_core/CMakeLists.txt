# components/tarot_core/CMakeLists.txt
idf_component_register(
    SRCS "tarot_core.cpp"
    INCLUDE_DIRS "."
)
# Moteur de regles pur C++17, aucune dependance AKA -> testable sur hote.
