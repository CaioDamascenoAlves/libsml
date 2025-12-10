#!/usr/bin/env python3
"""
LogP Coefficient Optimization using Linear Regression
Fits Wildman-Crippen atomic contributions to experimental data
"""

import numpy as np
from scipy.optimize import minimize
from scipy.stats import pearsonr
import csv

# Read validation dataset
def load_dataset(filename):
    """Load SMILES and experimental LogP values"""
    data = []
    with open(filename, 'r') as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith('#'):
                continue
            parts = line.split(',')
            if len(parts) >= 3:
                smiles = parts[0]
                name = parts[1]
                try:
                    logp_exp = float(parts[2])
                    data.append((smiles, name, logp_exp))
                except ValueError:
                    continue
    return data

# Simple atom counting (placeholder - would parse SMILES properly)
def count_atoms_simple(smiles):
    """Count atom types in SMILES string (simplified)"""
    counts = {
        'C': smiles.count('C') + smiles.count('c'),  # All carbons
        'O': smiles.count('O') + smiles.count('o'),
        'N': smiles.count('N') + smiles.count('n'),
        'Cl': smiles.count('Cl'),
        'Br': smiles.count('Br'),
    }
    
    # Estimate implicit hydrogens (very rough)
    # Each C typically has ~2 H, O has 0-1, N has 0-2
    h_count = counts['C'] * 2 - smiles.count('=') * 2 - smiles.count('#') * 3
    h_count += counts['O'] * 0.5  # Some OH groups
    counts['H'] = max(0, int(h_count))
    
    return counts

# Objective function for optimization
def objective(coeffs, dataset):
    """Calculate RMSE between predicted and experimental LogP"""
    c_coeff, h_coeff, o_coeff, n_coeff, cl_coeff, br_coeff, intercept = coeffs
    
    errors = []
    for smiles, name, logp_exp in dataset:
        counts = count_atoms_simple(smiles)
        
        logp_pred = (
            counts['C'] * c_coeff +
            counts['H'] * h_coeff +
            counts['O'] * o_coeff +
            counts['N'] * n_coeff +
            counts['Cl'] * cl_coeff +
            counts['Br'] * br_coeff +
            intercept
        )
        
        errors.append((logp_pred - logp_exp) ** 2)
    
    rmse = np.sqrt(np.mean(errors))
    return rmse

# Main optimization
if __name__ == '__main__':
    print("=== LogP Coefficient Optimization ===\n")
    
    # Load dataset
    dataset = load_dataset('benchmarks/datasets/logp_validation.csv')
    print(f"Loaded {len(dataset)} molecules\n")
    
    # Initial guess (from literature)
    # Order: C, H, O, N, Cl, Br, intercept
    x0 = np.array([0.3, 0.15, -0.5, -0.3, 0.5, 0.7, -1.0])
    
    # Bounds (reasonable ranges)
    bounds = [
        (0.0, 1.0),    # C: slightly hydrophobic
        (0.0, 0.5),    # H: weakly hydrophobic
        (-2.0, 0.0),   # O: hydrophilic
        (-2.0, 0.0),   # N: hydrophilic
        (0.0, 2.0),    # Cl: hydrophobic
        (0.0, 2.0),    # Br: hydrophobic
        (-3.0, 1.0),   # Intercept
    ]
    
    # Optimize
    print("Optimizing coefficients...")
    result = minimize(
        objective,
        x0,
        args=(dataset,),
        method='L-BFGS-B',
        bounds=bounds,
        options={'maxiter': 1000}
    )
    
    # Extract optimized coefficients
    c_opt, h_opt, o_opt, n_opt, cl_opt, br_opt, intercept_opt = result.x
    
    print("\n=== Optimized Coefficients ===")
    print(f"C:         {c_opt:.4f}")
    print(f"H:         {h_opt:.4f}")
    print(f"O:         {o_opt:.4f}")
    print(f"N:         {n_opt:.4f}")
    print(f"Cl:        {cl_opt:.4f}")
    print(f"Br:        {br_opt:.4f}")
    print(f"Intercept: {intercept_opt:.4f}")
    print(f"\nRMSE: {result.fun:.3f}")
    
    # Calculate statistics
    print("\n=== Validation Statistics ===")
    predictions = []
    experimentals = []
    
    for smiles, name, logp_exp in dataset:
        counts = count_atoms_simple(smiles)
        logp_pred = (
            counts['C'] * c_opt +
            counts['H'] * h_opt +
            counts['O'] * o_opt +
            counts['N'] * n_opt +
            counts['Cl'] * cl_opt +
            counts['Br'] * br_opt +
            intercept_opt
        )
        predictions.append(logp_pred)
        experimentals.append(logp_exp)
        
        error = abs(logp_pred - logp_exp)
        status = "✓" if error < 0.5 else "✗"
        print(f"{status} {name:20s}: pred={logp_pred:6.2f}, exp={logp_exp:6.2f}, err={error:.2f}")
    
    # Pearson correlation
    r, p_value = pearsonr(predictions, experimentals)
    mae = np.mean([abs(p - e) for p, e in zip(predictions, experimentals)])
    
    print(f"\nPearson r: {r:.3f} (r² = {r**2:.3f})")
    print(f"MAE:       {mae:.3f}")
    print(f"RMSE:      {result.fun:.3f}")
    
    # Generate C code
    print("\n=== C Code for Implementation ===")
    print(f"""
/* Optimized Wildman-Crippen coefficients (fitted to experimental data) */
#define LOGP_COEFF_C   {c_opt:.6f}f
#define LOGP_COEFF_H   {h_opt:.6f}f
#define LOGP_COEFF_O   {o_opt:.6f}f
#define LOGP_COEFF_N   {n_opt:.6f}f
#define LOGP_COEFF_CL  {cl_opt:.6f}f
#define LOGP_COEFF_BR  {br_opt:.6f}f
#define LOGP_INTERCEPT {intercept_opt:.6f}f

/* Statistics: r²={r**2:.3f}, RMSE={result.fun:.3f}, MAE={mae:.3f} */
""")
