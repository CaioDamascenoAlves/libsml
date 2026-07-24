/* Shim to compile smiles.h (+ smiles_algorithms.h) into a shared library */
#define SMILES_IMPLEMENTATION
#include "../../include/smiles.h"
#define SMILES_ALGORITHMS_IMPLEMENTATION
#include "../../include/smiles_algorithms.h"
#define SMILES_PROPERTIES_IMPLEMENTATION
#include "../../include/smiles_properties.h"
#define SMILES_I18N_IMPLEMENTATION
#include "../../include/smiles_i18n.h"
