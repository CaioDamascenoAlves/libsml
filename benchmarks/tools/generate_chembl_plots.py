#!/usr/bin/env python3
"""
Generate publication-quality plots for ChEMBL validation results.
Creates scatter plots, residual plots, and distributions suitable for LaTeX integration.

Usage:
    python generate_chembl_plots.py results/chembl_optimized_7092.csv

Output:
    - Scatter plots (TPSA, MW, LogP, HBA, HBD)
    - Residual plots (error analysis)
    - Distribution histograms
    - Performance timeline
    - All plots saved as PDF + PNG for LaTeX
"""

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import seaborn as sns
from scipy import stats
from pathlib import Path
import json
import argparse

# Set publication-quality style
plt.style.use('seaborn-v0_8-paper')
sns.set_context("paper", font_scale=1.2)
plt.rcParams['figure.dpi'] = 300
plt.rcParams['savefig.dpi'] = 300
plt.rcParams['font.family'] = 'serif'
plt.rcParams['font.serif'] = ['Computer Modern Roman']
plt.rcParams['text.usetex'] = False  # Set to True if LaTeX is installed
plt.rcParams['axes.labelsize'] = 11
plt.rcParams['axes.titlesize'] = 12
plt.rcParams['xtick.labelsize'] = 10
plt.rcParams['ytick.labelsize'] = 10
plt.rcParams['legend.fontsize'] = 10
plt.rcParams['figure.titlesize'] = 12

# Color palette for consistency
COLORS = {
    'primary': '#2C7BB6',    # Blue
    'secondary': '#D7191C',  # Red
    'tertiary': '#FDAE61',   # Orange
    'quaternary': '#ABD9E9', # Light blue
    'perfect': '#999999'     # Gray for perfect correlation line
}

def load_data(csv_path):
    """Load ChEMBL benchmark results."""
    df = pd.read_csv(csv_path)
    print(f"Loaded {len(df)} molecules from {csv_path}")
    print(f"Columns: {df.columns.tolist()}")
    return df

def calculate_statistics(y_true, y_pred):
    """Calculate comprehensive statistics for predictions."""
    # Remove NaN values
    mask = ~(np.isnan(y_true) | np.isnan(y_pred))
    y_true_clean = y_true[mask]
    y_pred_clean = y_pred[mask]
    
    if len(y_true_clean) < 2:
        return None
    
    # Linear regression
    slope, intercept, r_value, p_value, std_err = stats.linregress(y_true_clean, y_pred_clean)
    
    # Error metrics
    residuals = y_pred_clean - y_true_clean
    mae = np.mean(np.abs(residuals))
    rmse = np.sqrt(np.mean(residuals**2))
    
    return {
        'n': len(y_true_clean),
        'r2': r_value**2,
        'r': r_value,
        'p_value': p_value,
        'slope': slope,
        'intercept': intercept,
        'mae': mae,
        'rmse': rmse,
        'std_err': std_err
    }

def plot_scatter_with_regression(df, x_col, y_col, title, xlabel, ylabel, output_path, unit=''):
    """Create scatter plot with regression line and statistics."""
    fig, ax = plt.subplots(figsize=(6, 5))
    
    # Remove NaN values
    data = df[[x_col, y_col]].dropna()
    x = data[x_col].values
    y = data[y_col].values
    
    # Calculate statistics
    stats_dict = calculate_statistics(x, y)
    if stats_dict is None:
        print(f"Warning: Not enough data for {title}")
        return
    
    # Scatter plot
    ax.scatter(x, y, alpha=0.5, s=20, color=COLORS['primary'], edgecolors='none', label='Data')
    
    # Perfect correlation line (y=x)
    lim_min = min(x.min(), y.min())
    lim_max = max(x.max(), y.max())
    ax.plot([lim_min, lim_max], [lim_min, lim_max], 
            'k--', linewidth=1.5, alpha=0.3, label='Perfect correlation', color=COLORS['perfect'])
    
    # Regression line
    x_fit = np.linspace(x.min(), x.max(), 100)
    y_fit = stats_dict['slope'] * x_fit + stats_dict['intercept']
    ax.plot(x_fit, y_fit, '-', linewidth=2, color=COLORS['secondary'], 
            label=f"Linear fit (y={stats_dict['slope']:.3f}x+{stats_dict['intercept']:.3f})")
    
    # Add statistics text box
    textstr = '\n'.join([
        f"$n$ = {stats_dict['n']}",
        f"$r^2$ = {stats_dict['r2']:.4f}",
        f"$r$ = {stats_dict['r']:.4f}",
        f"RMSE = {stats_dict['rmse']:.2f} {unit}",
        f"MAE = {stats_dict['mae']:.2f} {unit}",
        f"$p$ < {stats_dict['p_value']:.1e}"
    ])
    
    props = dict(boxstyle='round', facecolor='white', alpha=0.8, edgecolor='gray', linewidth=0.5)
    ax.text(0.05, 0.95, textstr, transform=ax.transAxes, fontsize=9,
            verticalalignment='top', bbox=props, family='monospace')
    
    # Labels and formatting
    ax.set_xlabel(xlabel, fontsize=11)
    ax.set_ylabel(ylabel, fontsize=11)
    ax.set_title(title, fontsize=12, fontweight='bold')
    ax.legend(loc='lower right', fontsize=9, framealpha=0.9)
    ax.grid(True, alpha=0.3, linestyle='--', linewidth=0.5)
    ax.set_aspect('equal', adjustable='box')
    
    # Tight layout
    plt.tight_layout()
    
    # Save both PDF (for LaTeX) and PNG (for preview)
    plt.savefig(output_path.replace('.pdf', '.pdf'), format='pdf', bbox_inches='tight')
    plt.savefig(output_path.replace('.pdf', '.png'), format='png', bbox_inches='tight', dpi=300)
    plt.close()
    
    print(f"✓ Saved {output_path} (PDF + PNG)")
    return stats_dict

def plot_residuals(df, x_col, y_col, title, xlabel, output_path, unit=''):
    """Create residual plot to analyze prediction errors."""
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 4.5))
    
    # Remove NaN values
    data = df[[x_col, y_col]].dropna()
    x = data[x_col].values
    y = data[y_col].values
    
    residuals = y - x
    
    # Plot 1: Residuals vs predicted values
    ax1.scatter(x, residuals, alpha=0.5, s=20, color=COLORS['primary'], edgecolors='none')
    ax1.axhline(y=0, color=COLORS['secondary'], linestyle='--', linewidth=2, label='Zero error')
    ax1.set_xlabel(xlabel, fontsize=11)
    ax1.set_ylabel(f'Residuals (libsml - RDKit) {unit}', fontsize=11)
    ax1.set_title('Residual Plot', fontsize=12, fontweight='bold')
    ax1.grid(True, alpha=0.3, linestyle='--', linewidth=0.5)
    ax1.legend(loc='best', fontsize=9)
    
    # Add statistics
    mae = np.mean(np.abs(residuals))
    rmse = np.sqrt(np.mean(residuals**2))
    textstr = f"MAE = {mae:.2f} {unit}\nRMSE = {rmse:.2f} {unit}"
    props = dict(boxstyle='round', facecolor='white', alpha=0.8, edgecolor='gray', linewidth=0.5)
    ax1.text(0.05, 0.95, textstr, transform=ax1.transAxes, fontsize=9,
             verticalalignment='top', bbox=props, family='monospace')
    
    # Plot 2: Residual distribution histogram
    ax2.hist(residuals, bins=30, alpha=0.7, color=COLORS['primary'], edgecolor='black', linewidth=0.5)
    ax2.axvline(x=0, color=COLORS['secondary'], linestyle='--', linewidth=2, label='Zero error')
    ax2.set_xlabel(f'Residuals {unit}', fontsize=11)
    ax2.set_ylabel('Frequency', fontsize=11)
    ax2.set_title('Residual Distribution', fontsize=12, fontweight='bold')
    ax2.grid(True, alpha=0.3, linestyle='--', linewidth=0.5, axis='y')
    ax2.legend(loc='best', fontsize=9)
    
    # Add normal distribution curve
    mu, sigma = residuals.mean(), residuals.std()
    x_norm = np.linspace(residuals.min(), residuals.max(), 100)
    y_norm = stats.norm.pdf(x_norm, mu, sigma) * len(residuals) * (residuals.max() - residuals.min()) / 30
    ax2.plot(x_norm, y_norm, 'r-', linewidth=2, label=f'Normal($\\mu$={mu:.2f}, $\\sigma$={sigma:.2f})')
    ax2.legend(loc='best', fontsize=9)
    
    plt.suptitle(title, fontsize=13, fontweight='bold', y=1.02)
    plt.tight_layout()
    
    # Save both formats
    plt.savefig(output_path.replace('.pdf', '.pdf'), format='pdf', bbox_inches='tight')
    plt.savefig(output_path.replace('.pdf', '.png'), format='png', bbox_inches='tight', dpi=300)
    plt.close()
    
    print(f"✓ Saved {output_path} (PDF + PNG)")

def plot_property_distributions(df, properties, output_path):
    """Create distribution plots for all molecular properties."""
    fig, axes = plt.subplots(2, 3, figsize=(15, 10))
    axes = axes.flatten()
    
    prop_info = [
        ('rdkit_tpsa', 'TPSA', 'Ų', COLORS['primary']),
        ('rdkit_mw', 'Molecular Weight', 'Da', COLORS['secondary']),
        ('rdkit_logp', 'LogP', '', COLORS['tertiary']),
        ('rdkit_hba', 'H-Bond Acceptors', '', COLORS['quaternary']),
        ('rdkit_hbd', 'H-Bond Donors', '', COLORS['primary']),
        ('success', 'Parse Success Rate', '', COLORS['secondary'])
    ]
    
    for idx, (col, label, unit, color) in enumerate(prop_info):
        ax = axes[idx]
        
        if col == 'success':
            # Success rate pie chart
            success_rate = (df['libsml_success'] == True).sum() / len(df) * 100
            ax.pie([success_rate, 100-success_rate], 
                   labels=[f'Success\n({success_rate:.1f}%)', f'Failed\n({100-success_rate:.1f}%)'],
                   colors=[COLORS['primary'], COLORS['secondary']],
                   autopct='%1.1f%%', startangle=90, textprops={'fontsize': 10})
            ax.set_title('Parser Success Rate', fontsize=12, fontweight='bold')
        else:
            # Histogram
            data = df[col].dropna()
            ax.hist(data, bins=40, alpha=0.7, color=color, edgecolor='black', linewidth=0.5)
            ax.set_xlabel(f'{label} {unit}', fontsize=11)
            ax.set_ylabel('Frequency', fontsize=11)
            ax.set_title(f'{label} Distribution', fontsize=12, fontweight='bold')
            ax.grid(True, alpha=0.3, linestyle='--', linewidth=0.5, axis='y')
            
            # Add statistics
            textstr = f"$\\mu$ = {data.mean():.2f}\n$\\sigma$ = {data.std():.2f}\nMin = {data.min():.2f}\nMax = {data.max():.2f}"
            props = dict(boxstyle='round', facecolor='white', alpha=0.8, edgecolor='gray', linewidth=0.5)
            ax.text(0.70, 0.95, textstr, transform=ax.transAxes, fontsize=8,
                    verticalalignment='top', bbox=props, family='monospace')
    
    plt.suptitle('Molecular Property Distributions (ChEMBL 36 Subset)', fontsize=14, fontweight='bold', y=0.995)
    plt.tight_layout()
    
    # Save both formats
    plt.savefig(output_path.replace('.pdf', '.pdf'), format='pdf', bbox_inches='tight')
    plt.savefig(output_path.replace('.pdf', '.png'), format='png', bbox_inches='tight', dpi=300)
    plt.close()
    
    print(f"✓ Saved {output_path} (PDF + PNG)")

def generate_latex_table(stats_results, output_path):
    """Generate LaTeX table code with statistics."""
    latex = r"""\begin{table}[h]
\centering
\caption{Validação Estatística ChEMBL 36 (n=7,092 moléculas)}
\label{tab:chembl_validation_stats}
\small
\begin{tabular}{|l|r|r|r|r|r|}
\hline
\textbf{Propriedade} & \textbf{$n$} & \textbf{$r^2$} & \textbf{RMSE} & \textbf{MAE} & \textbf{$p$-valor} \\
\hline
"""
    
    for prop_name, stats in stats_results.items():
        if stats:
            latex += f"{prop_name} & {stats['n']} & {stats['r2']:.4f} & {stats['rmse']:.2f} & {stats['mae']:.2f} & <{stats['p_value']:.1e} \\\\\n"
    
    latex += r"""\hline
\end{tabular}
\end{table}"""
    
    with open(output_path, 'w') as f:
        f.write(latex)
    
    print(f"✓ Saved LaTeX table: {output_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate ChEMBL validation plots')
    parser.add_argument('csv_file', help='Path to ChEMBL benchmark CSV file')
    parser.add_argument('--output-dir', default='results/plots', help='Output directory for plots')
    args = parser.parse_args()
    
    # Create output directory
    output_dir = Path(args.output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)
    
    print("="*80)
    print("ChEMBL Validation Plot Generator")
    print("="*80)
    
    # Load data
    df = load_data(args.csv_file)
    
    # Filter only successful parses for property validation
    # Success is determined by non-NaN values in libsml columns
    df['libsml_success'] = ~df['libsml_tpsa'].isna()
    df_success = df[df['libsml_success'] == True].copy()
    print(f"\nSuccessful parses: {len(df_success)} / {len(df)} ({len(df_success)/len(df)*100:.1f}%)")
    
    stats_results = {}
    
    # 1. TPSA Scatter Plot
    print("\n[1/8] Generating TPSA scatter plot...")
    stats_results['TPSA'] = plot_scatter_with_regression(
        df_success, 
        'rdkit_tpsa', 'libsml_tpsa',
        'TPSA Validation: libsml vs RDKit',
        'RDKit TPSA (Ų)',
        'libsml TPSA (Ų)',
        str(output_dir / 'scatter_tpsa.pdf'),
        unit='Ų'
    )
    
    # 2. Molecular Weight Scatter Plot
    print("[2/8] Generating MW scatter plot...")
    stats_results['MW'] = plot_scatter_with_regression(
        df_success,
        'rdkit_mw', 'libsml_mw',
        'Molecular Weight Validation: libsml vs RDKit',
        'RDKit MW (Da)',
        'libsml MW (Da)',
        str(output_dir / 'scatter_mw.pdf'),
        unit='Da'
    )
    
    # 3. LogP Scatter Plot
    print("[3/8] Generating LogP scatter plot...")
    stats_results['LogP'] = plot_scatter_with_regression(
        df_success,
        'rdkit_logp', 'libsml_logp',
        'LogP Validation: libsml vs RDKit',
        'RDKit LogP',
        'libsml LogP',
        str(output_dir / 'scatter_logp.pdf')
    )
    
    # 4. HBA Scatter Plot
    print("[4/8] Generating HBA scatter plot...")
    stats_results['HBA'] = plot_scatter_with_regression(
        df_success,
        'rdkit_hba', 'libsml_hba',
        'H-Bond Acceptors Validation: libsml vs RDKit',
        'RDKit HBA',
        'libsml HBA',
        str(output_dir / 'scatter_hba.pdf')
    )
    
    # 5. HBD Scatter Plot
    print("[5/8] Generating HBD scatter plot...")
    stats_results['HBD'] = plot_scatter_with_regression(
        df_success,
        'rdkit_hbd', 'libsml_hbd',
        'H-Bond Donors Validation: libsml vs RDKit',
        'RDKit HBD',
        'libsml HBD',
        str(output_dir / 'scatter_hbd.pdf')
    )
    
    # 6. TPSA Residuals
    print("[6/8] Generating TPSA residual plot...")
    plot_residuals(
        df_success,
        'rdkit_tpsa', 'libsml_tpsa',
        'TPSA Residual Analysis',
        'RDKit TPSA (Ų)',
        str(output_dir / 'residuals_tpsa.pdf'),
        unit='Ų'
    )
    
    # 7. MW Residuals
    print("[7/8] Generating MW residual plot...")
    plot_residuals(
        df_success,
        'rdkit_mw', 'libsml_mw',
        'Molecular Weight Residual Analysis',
        'RDKit MW (Da)',
        str(output_dir / 'residuals_mw.pdf'),
        unit='Da'
    )
    
    # 8. Property Distributions
    print("[8/8] Generating property distributions...")
    plot_property_distributions(
        df,
        ['rdkit_tpsa', 'rdkit_mw', 'rdkit_logp', 'rdkit_hba', 'rdkit_hbd'],
        str(output_dir / 'distributions.pdf')
    )
    
    # Generate LaTeX table
    print("\n[LaTeX] Generating statistics table...")
    generate_latex_table(stats_results, str(output_dir / 'stats_table.tex'))
    
    # Save statistics as JSON
    stats_json_path = output_dir / 'statistics_summary.json'
    with open(stats_json_path, 'w') as f:
        json.dump(stats_results, f, indent=2)
    print(f"✓ Saved statistics JSON: {stats_json_path}")
    
    # Print summary
    print("\n" + "="*80)
    print("SUMMARY")
    print("="*80)
    print(f"Total molecules: {len(df)}")
    print(f"Successful parses: {len(df_success)} ({len(df_success)/len(df)*100:.1f}%)")
    print(f"\nStatistical Results:")
    for prop, stats in stats_results.items():
        if stats:
            print(f"  {prop:8s}: r²={stats['r2']:.4f}, RMSE={stats['rmse']:.2f}, MAE={stats['mae']:.2f}, n={stats['n']}")
    
    print(f"\n✓ All plots saved to: {output_dir}/")
    print("  - PDF files (for LaTeX inclusion)")
    print("  - PNG files (for preview/presentations)")
    print("  - LaTeX table code (stats_table.tex)")
    print("  - JSON statistics (statistics_summary.json)")
    print("\n" + "="*80)

if __name__ == '__main__':
    main()
