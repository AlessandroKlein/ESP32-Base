#!/usr/bin/env python3
"""Valida config_master.h generando errores legibles antes de compilar."""
import re
import sys
import os

def validate(filepath):
    if not os.path.exists(filepath):
        print(f"ERROR: File not found: {filepath}")
        return 1
    
    with open(filepath, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # Extraer defines de pines
    pins = {}
    for m in re.finditer(r'#define\s+(PIN_\w+)\s+(\d+)', content):
        pins[m.group(1)] = int(m.group(2))
    
    # Detectar duplicados (excluyendo 0)
    used = {}
    errors = []
    for name, val in pins.items():
        if val == 0:
            continue
        if val in used:
            errors.append(f"CONFLICTO: {name} = {val} ya usado por {used[val]}")
        else:
            used[val] = name
    
    # Extraer direcciones I²C
    i2c = {}
    for m in re.finditer(r'#define\s+(I2C_ADDR_\w+)\s+(0x[0-9A-Fa-f]+)', content):
        i2c[m.group(1)] = int(m.group(2), 16)
    
    used_i2c = {}
    for name, val in i2c.items():
        if val == 0:
            continue
        if val in used_i2c:
            errors.append(f"CONFLICTO I2C: {name} = 0x{val:02X} ya usado por {used_i2c[val]}")
        else:
            used_i2c[val] = name
    
    # Verificar grupos mutuamente excluyentes (solo advertencia, el dominio valida)
    exclusive_groups = [
        ["USE_SENSOR_BME280", "USE_SENSOR_BMP280"],
        ["USE_SENSOR_SHT31", "USE_SENSOR_SHT40"],
        ["USE_SENSOR_AHT20", "USE_SENSOR_AHT10"],
    ]
    
    warnings = []
    for group in exclusive_groups:
        enabled = [g for g in group if re.search(rf'#define\s+{g}\s+1', content)]
        if len(enabled) > 1:
            warnings.append(f"ADVERTENCIA: Sensores mutuamente excluyentes habilitados: {', '.join(enabled)}")
    
    if warnings:
        print("\n".join(warnings))
    
    if errors:
        print("\n".join(errors))
        return 1
    
    print(f"OK: {len(pins)} pines, {len(i2c)} dir I2C validados sin conflictos")
    return 0

if __name__ == "__main__":
    target = sys.argv[1] if len(sys.argv) > 1 else "include/config_master.h"
    sys.exit(validate(target))