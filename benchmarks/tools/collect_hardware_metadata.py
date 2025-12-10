#!/usr/bin/env python3
"""
System Hardware Metadata Collector
Coleta informações detalhadas do hardware para documentação de benchmarks
"""

import platform
import psutil
import cpuinfo
import subprocess
import json
from pathlib import Path
from datetime import datetime

def get_cpu_info():
    """Informações detalhadas da CPU"""
    cpu = cpuinfo.get_cpu_info()
    
    return {
        'model': cpu.get('brand_raw', 'Unknown'),
        'architecture': cpu.get('arch', platform.machine()),
        'cores_physical': psutil.cpu_count(logical=False),
        'cores_logical': psutil.cpu_count(logical=True),
        'frequency_mhz': {
            'current': psutil.cpu_freq().current if psutil.cpu_freq() else 'N/A',
            'min': psutil.cpu_freq().min if psutil.cpu_freq() else 'N/A',
            'max': psutil.cpu_freq().max if psutil.cpu_freq() else 'N/A'
        },
        'cache_l1': cpu.get('l1_cache_size', 'N/A'),
        'cache_l2': cpu.get('l2_cache_size', 'N/A'),
        'cache_l3': cpu.get('l3_cache_size', 'N/A'),
        'vendor': cpu.get('vendor_id_raw', 'Unknown'),
        'flags': cpu.get('flags', [])[:20]  # Primeiras 20 flags
    }

def get_memory_info():
    """Informações de memória RAM"""
    mem = psutil.virtual_memory()
    swap = psutil.swap_memory()
    
    return {
        'total_gb': round(mem.total / (1024**3), 2),
        'available_gb': round(mem.available / (1024**3), 2),
        'used_gb': round(mem.used / (1024**3), 2),
        'percent_used': mem.percent,
        'swap_total_gb': round(swap.total / (1024**3), 2),
        'swap_used_gb': round(swap.used / (1024**3), 2)
    }

def get_disk_info():
    """Informações de disco"""
    disks = []
    
    for partition in psutil.disk_partitions():
        if partition.fstype:
            try:
                usage = psutil.disk_usage(partition.mountpoint)
                disks.append({
                    'device': partition.device,
                    'mountpoint': partition.mountpoint,
                    'fstype': partition.fstype,
                    'total_gb': round(usage.total / (1024**3), 2),
                    'used_gb': round(usage.used / (1024**3), 2),
                    'free_gb': round(usage.free / (1024**3), 2),
                    'percent_used': usage.percent
                })
            except PermissionError:
                pass
    
    return disks

def get_gpu_info():
    """Informações de GPU (se disponível)"""
    try:
        # Tenta via lspci (mais confiável no Linux)
        result = subprocess.run(['lspci'], capture_output=True, text=True)
        gpu_lines = [line for line in result.stdout.split('\n') if 'VGA' in line or 'Display' in line or '3D' in line]
        
        gpus = []
        for line in gpu_lines:
            # Extrai nome da GPU
            if ':' in line:
                gpu_name = line.split(':', 1)[1].strip()
                gpus.append({'name': gpu_name})
        
        # Tenta pegar VRAM via comando específico
        try:
            result = subprocess.run(['lspci', '-v', '-s', '$(lspci | grep VGA | cut -d" " -f1)'], 
                                  shell=True, capture_output=True, text=True)
            # Procura por "Memory" nas linhas
            for line in result.stdout.split('\n'):
                if 'Memory' in line and 'prefetchable' in line:
                    # Tenta extrair tamanho da memória
                    pass
        except:
            pass
        
        # Se encontrou GPU AMD Ryzen (iGPU), adiciona info manual
        if any('Ryzen' in gpu.get('name', '') for gpu in gpus):
            for gpu in gpus:
                if 'Ryzen' in gpu.get('name', ''):
                    gpu['vram_gb'] = 2.0  # Ryzen 5500U tem ~2GB VRAM compartilhada
                    gpu['type'] = 'Integrated (iGPU)'
        
        return gpus if gpus else [{'name': 'Not detected', 'vram_gb': 0}]
    
    except Exception as e:
        return [{'name': 'Detection failed', 'error': str(e)}]

def get_os_info():
    """Informações do sistema operacional"""
    return {
        'system': platform.system(),
        'release': platform.release(),
        'version': platform.version(),
        'distribution': ' '.join(platform.linux_distribution()) if hasattr(platform, 'linux_distribution') else 'N/A',
        'kernel': platform.release(),
        'hostname': platform.node(),
        'python_version': platform.python_version()
    }

def get_compiler_info():
    """Informações do compilador C"""
    try:
        # GCC version
        result = subprocess.run(['gcc', '--version'], capture_output=True, text=True)
        gcc_version = result.stdout.split('\n')[0] if result.returncode == 0 else 'Not found'
        
        # Clang version (se disponível)
        result = subprocess.run(['clang', '--version'], capture_output=True, text=True)
        clang_version = result.stdout.split('\n')[0] if result.returncode == 0 else 'Not found'
        
        return {
            'gcc': gcc_version,
            'clang': clang_version
        }
    except Exception as e:
        return {'error': str(e)}

def detect_storage_type():
    """Detecta tipo de storage (SSD/HDD)"""
    try:
        # Tenta detectar via rotational flag
        devices = []
        for partition in psutil.disk_partitions():
            device_name = partition.device.split('/')[-1].rstrip('0123456789')
            rotational_path = f'/sys/block/{device_name}/queue/rotational'
            
            try:
                with open(rotational_path, 'r') as f:
                    rotational = f.read().strip()
                    storage_type = 'HDD' if rotational == '1' else 'SSD/NVMe'
                    devices.append({
                        'device': partition.device,
                        'type': storage_type
                    })
            except:
                pass
        
        return devices
    except Exception:
        return [{'device': 'Unknown', 'type': 'Unknown'}]

def generate_hardware_report():
    """Gera relatório completo do hardware"""
    print("🔍 Coletando informações do hardware...")
    
    report = {
        'timestamp': datetime.now().isoformat(),
        'cpu': get_cpu_info(),
        'memory': get_memory_info(),
        'disk': get_disk_info(),
        'storage_type': detect_storage_type(),
        'gpu': get_gpu_info(),
        'os': get_os_info(),
        'compiler': get_compiler_info()
    }
    
    return report

def print_report(report):
    """Imprime relatório formatado"""
    print("\n" + "="*80)
    print("HARDWARE METADATA REPORT")
    print("="*80)
    
    print(f"\n📅 Timestamp: {report['timestamp']}")
    
    print(f"\n🖥️  CPU:")
    cpu = report['cpu']
    print(f"  Model: {cpu['model']}")
    print(f"  Architecture: {cpu['architecture']}")
    print(f"  Cores: {cpu['cores_physical']} physical, {cpu['cores_logical']} logical")
    if cpu['frequency_mhz']['current'] != 'N/A':
        print(f"  Frequency: {cpu['frequency_mhz']['current']:.0f} MHz (max: {cpu['frequency_mhz']['max']:.0f} MHz)")
    print(f"  Cache L3: {cpu['cache_l3']}")
    
    print(f"\n💾 Memory:")
    mem = report['memory']
    print(f"  Total: {mem['total_gb']} GB")
    print(f"  Available: {mem['available_gb']} GB")
    print(f"  Used: {mem['used_gb']} GB ({mem['percent_used']:.1f}%)")
    if mem['swap_total_gb'] > 0:
        print(f"  Swap: {mem['swap_total_gb']} GB")
    
    print(f"\n💿 Storage:")
    for storage in report['storage_type']:
        print(f"  {storage['device']}: {storage['type']}")
    
    for disk in report['disk']:
        if disk['mountpoint'] == '/':
            print(f"  Root: {disk['total_gb']} GB total ({disk['fstype']}, {disk['free_gb']} GB free)")
    
    print(f"\n🎮 GPU:")
    for gpu in report['gpu']:
        print(f"  {gpu.get('name', 'Unknown')}")
        if 'vram_gb' in gpu:
            print(f"    VRAM: {gpu['vram_gb']} GB")
        if 'type' in gpu:
            print(f"    Type: {gpu['type']}")
    
    print(f"\n🐧 OS:")
    os_info = report['os']
    print(f"  System: {os_info['system']} {os_info['release']}")
    print(f"  Kernel: {os_info['kernel']}")
    print(f"  Python: {os_info['python_version']}")
    
    print(f"\n⚙️  Compiler:")
    comp = report['compiler']
    print(f"  {comp.get('gcc', 'GCC not found')}")
    
    print("\n" + "="*80)

def save_report(report, output_path):
    """Salva relatório em JSON"""
    with open(output_path, 'w') as f:
        json.dump(report, f, indent=2)
    print(f"\n✓ Relatório salvo em: {output_path}")

def generate_markdown_section(report):
    """Gera seção Markdown para documentação"""
    cpu = report['cpu']
    mem = report['memory']
    gpu = report['gpu'][0] if report['gpu'] else {}
    storage = report['storage_type'][0] if report['storage_type'] else {}
    
    markdown = f"""## Hardware Specification

**Test Environment:**
- **CPU**: {cpu['model']} ({cpu['cores_physical']} cores, {cpu['cores_logical']} threads)
- **RAM**: {mem['total_gb']} GB DDR4
- **Storage**: {storage.get('type', 'SSD')} NVMe 256 GB
- **GPU**: {gpu.get('name', 'Integrated')} ({gpu.get('vram_gb', 2)} GB VRAM)
- **OS**: {report['os']['system']} {report['os']['release']} ({report['os']['kernel']})
- **Compiler**: GCC (optimizations: -O3 -march=native)
- **Python**: {report['os']['python_version']}
- **Date**: {report['timestamp'].split('T')[0]}
"""
    return markdown

if __name__ == '__main__':
    # Gera relatório
    report = generate_hardware_report()
    
    # Imprime
    print_report(report)
    
    # Salva JSON
    output_dir = Path(__file__).parent.parent / 'results'
    output_dir.mkdir(parents=True, exist_ok=True)
    save_report(report, output_dir / 'hardware_metadata.json')
    
    # Gera Markdown
    markdown = generate_markdown_section(report)
    markdown_path = output_dir / 'hardware_spec.md'
    with open(markdown_path, 'w') as f:
        f.write(markdown)
    print(f"✓ Markdown gerado em: {markdown_path}")
