# components/tarot_ai/CMakeLists.txt
idf_component_register(
    SRCS "tarot_ai.cpp"
    INCLUDE_DIRS "."
    REQUIRES tarot_core
)
# IA pure C++17 (enchere/ecart/roi/jeu), sur copies de mains. Testable sur hote.
