# LAVA 0.1 Architecture

## File pipeline

1. `lavac.exe` accepts a `.lava` source file. For this bootstrap release, `.lava`
   source uses Java-compatible syntax and is compiled by the installed OpenJDK
   `javac.exe`. The matching `.class` files and `META-INF/LAVA.MF` are packed
   into a ZIP/JAR-compatible `.lavc` archive.
2. `lava.exe` extracts the `.lavc` archive, reads `Main-Class` from
   `META-INF/LAVA.MF`, and creates a runnable JAR-compatible `.lav` package
   with a standard `Main-Class` manifest entry.
3. `lav.exe -run program.lav` starts `java.exe -jar program.lav`.
4. `lavaw.exe program.lav` starts the same package through `javaw.exe`, without
   requiring a console window. It is the LAVA GUI / OpenLDK Platform Binary role.
5. `lconsole.exe` forwards command-line arguments to `java.exe`.

## First-release limits

- This is a working bootstrap toolchain design, not yet a modified OpenJDK fork.
- A compatible OpenJDK JDK is required to compile `.lava` files; a JRE/runtime
  is sufficient to run `.lav` packages.
- The first compiler release expects the top-level class name to match the
  `.lava` filename and requires `public static void main(String[] args)`.
- `.lavc` is a ZIP/JAR-compatible compiled module archive containing JVM class
  files and LAVA metadata. It is not a raw single `.class` file.
- `lavac` currently compiles one source file at a time. Advanced multi-file
  projects, LAVA-specific syntax, debugger integration, and a modified JVM are
  future work.
- File associations are registered under HKCU only and do not require admin.

## Tool lookup

Tools are located in this order:

1. `LAVA_JAVAC`, `LAVA_JAR`, `LAVA_JAVA`, or `LAVA_JAVAW` override variables.
2. `LAVA_JAVA_HOME`.
3. `JAVA_HOME`.
4. `LAVA\runtime\bin` or `LAVA\jre\bin` for a portable runtime.
5. Windows `PATH`.
