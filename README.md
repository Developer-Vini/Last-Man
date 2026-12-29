# Last-Man

As the name of the "game" already says, the last man, that is, you are lost in a forest as the last survivor. While traveling, your car exploded and you kind of died (you just became delirious), now, you live trapped in a world where there is no one, there is only you, trees and the sky

![alt text](image.png)
![alt text](image-1.png)

As you can see, the graphics are very incredible, I didn't expect this result.

# Technologies

- C
- OpenGL
- GLFW
- GLAD
- KHR
- CLGM

# Run

To run this project, you need:

- Windows
- GCC (MinGW-w64)
- OpenGL 3.3 or others

Open the terminal in the project folder and compile
```powershell
gcc src/*.c -o lastman.exe -Iinclude -Llibs -lglfw3 -lopengl32 -lgdi32 -lm
```
Then, run the executable
```powershel
.\lastman.exe
```

Or if you prefer (it's an even faster way, you can download the executable in the tags)

# Licence

The project is licensed by MIT