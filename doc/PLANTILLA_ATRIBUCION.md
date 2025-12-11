# Plantilla de Autoría para Nuevos Archivos

Esta plantilla estandariza cómo agregar información de autoría a nuevos archivos del proyecto.

---

## Para Archivos Markdown (.md)

### Ubicación
Inmediatamente después del título principal (# Título)

### Formato

```markdown
# Título del Documento

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: [Descripción del tema específico]  
**Versión**: Diciembre 2024

---

[Resto del contenido]
```

### Ejemplos

#### Guía de Usuario
```markdown
# Guía de Usuario - Sistema de Control PID

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Guía paso a paso para usuarios finales  
**Versión**: Diciembre 2024

---
```

#### Documento Técnico
```markdown
# Arquitectura de Sistemas en Tiempo Real

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Patrones de arquitectura para sistemas concurrentes  
**Versión**: Diciembre 2024

---
```

#### Exercicios o Tareas
```markdown
# Ejercicios Prácticos - Módulo IPC

## Autoría

**Diseño pedagógico**: Corsino  
**Implementación**: GitHub Copilot  
**Tema**: Ejercicios de programación de colas de mensajes POSIX  
**Versión**: Diciembre 2024

---
```

---

## Para Archivos de Código Fuente (.c/.h/.cpp)

(Si se agregan en el futuro)

### Ubicación
En comentario Doxygen al inicio del archivo

### Formato

```c
/*
 * @file nombre.cpp
 * 
 * @author Corsino (diseño arquitectónico)
 * @author GitHub Copilot (implementación técnica)
 * 
 * @brief Descripción breve del módulo/componente
 * 
 * @details
 *   Descripción detallada de qué hace este módulo
 *   en el contexto del sistema.
 * 
 * @usage
 *   Ejemplos de cómo utilizar este módulo.
 * 
 * Compilar: cmake --build build --target nombre_target
 * 
 * @version 1.0 (Diciembre 2024)
 */
```

---

## Contexto General del Proyecto

Mantener consistente en TODOS los archivos:

- **Diseño pedagógico**: Siempre Corsino
- **Implementación**: Siempre GitHub Copilot
- **Curso**: Sistemas de Tiempo Real
- **Versión**: Diciembre 2024

---

## Checklist para Nuevos Archivos

Cuando agregues un nuevo archivo:

- [ ] ¿Es un archivo .md de documentación?
  - [ ] Agregó sección "## Autoría" tras el título
  - [ ] Especificó tema o contexto específico
  - [ ] Incluyó versión (Diciembre 2024)

- [ ] ¿Es un archivo de código fuente (.c/.h/.cpp)?
  - [ ] Agregó encabezado Doxygen con @author
  - [ ] Incluye @brief y @details
  - [ ] Documentó compilación y uso

- [ ] ¿La información es consistente?
  - [ ] Autores son correctos
  - [ ] Contexto académico está presente
  - [ ] Formato sigue la plantilla

---

## Preguntas Frecuentes

### ¿Qué pasa si creo un subdirectorio con más documentación?

Aplica la misma plantilla a TODOS los archivos .md en ese subdirectorio. Ejemplo:

```
doc/
├── ATRIBUCION.md
├── PLANTILLA_ATRIBUCION.md
├── DISEÑO_*.md          ← Cada uno con su "## Autoría"
├── tutoriales/
│   ├── basico.md        ← También con "## Autoría"
│   ├── avanzado.md      ← También con "## Autoría"
```

### ¿Cambio el orden de autores por tema?

No. Mantén siempre:
1. **Corsino** (diseño pedagógico)
2. **GitHub Copilot** (implementación)

Esto facilita búsquedas y consistencia.

### ¿Debo actualizar archivos antiguos?

Sí. Si modificas un archivo antiguo que no tiene autoría, agrega la sección.

---

## Verificación Automática

```bash
# Ver todos los archivos sin autoría
find /home/corsino/Work/Interfaz_Control -name "*.md" -type f ! -exec grep -l "## Autoría" {} \;

# Contar archivos con autoría
grep -r "## Autoría" /home/corsino/Work/Interfaz_Control --include="*.md" | wc -l
```

---

**Última actualización**: Diciembre 2024  
**Responsable**: GitHub Copilot  
**Supervisión**: Corsino
