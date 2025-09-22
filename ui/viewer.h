#ifndef VIEWER_H
#define VIEWER_H

// This class will manage all 3D rendering for the viewport.
class Viewer {
public:
    Viewer();
    ~Viewer();

    // Call this once after OpenGL is ready to set up shaders, buffers, etc.
    void setup();

    // This is the main function to draw the 3D scene each frame.
    void render();

private:
    // Private methods to draw specific parts of the scene
    void drawGrid();
    void drawModels();

    // Member variables for shaders, camera, model data, etc.
    // unsigned int gridShaderProgram;
    // unsigned int modelShaderProgram;
};

#endif // VIEWER_H