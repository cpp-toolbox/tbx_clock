#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "window/window.hpp"

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <numbers>
#include <ctime>

unsigned int SCREEN_WIDTH = 640;
unsigned int SCREEN_HEIGHT = 480;

static const char *vertex_shader_text = "#version 330 core\n"
                                        "layout (location = 0) in vec3 aPos;\n"
                                        "uniform mat4 transform;\n"
                                        "void main()\n"
                                        "{\n"
                                        "   gl_Position = transform * vec4(aPos.x, aPos.y, aPos.z, 1.0);\n"
                                        "}\0";

static const char *fragment_shader_text = "#version 330 core\n"
                                          "out vec4 FragColor;\n"
                                          "uniform vec3 color;\n"
                                          "void main()\n"
                                          "{\n"
                                          "   FragColor = vec4(color, 1.0f);\n"
                                          "}\n\0";

static void error_callback(int error, const char *description) { fprintf(stderr, "Error: %s\n", description); }

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
}

static void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    // force square window by setting window size to the minimum dimension (doesn't work on my wayland computer)
    int size = (width < height) ? width : height;
    glfwSetWindowSize(window, size, size);
}

struct ClockData {
    GLuint vao_circle;
    GLuint vbo_circle;
    GLuint vao_hand;
    GLuint vbo_hand;
    GLuint vao_tick;
    GLuint vbo_tick;
    int circle_vertex_count;
};

void create_identity_matrix(float *mat) {
    for (int i = 0; i < 16; i++)
        mat[i] = 0.0f;
    mat[0] = mat[5] = mat[10] = mat[15] = 1.0f;
}

void create_rotation_matrix(float angle, float *mat) {
    create_identity_matrix(mat);
    float c = cos(angle);
    float s = sin(angle);
    mat[0] = c;
    mat[1] = s;
    mat[4] = -s;
    mat[5] = c;
}

void create_scale_matrix(float sx, float sy, float *mat) {
    create_identity_matrix(mat);
    mat[0] = sx;
    mat[5] = sy;
}

void multiply_matrices(float *a, float *b, float *result) {
    float temp[16];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            temp[i * 4 + j] = 0;
            for (int k = 0; k < 4; k++) {
                temp[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
    for (int i = 0; i < 16; i++)
        result[i] = temp[i];
}

ClockData prepare_clock_data() {
    ClockData data;

    // create circle outline
    const int segments = 60;
    float circle_vertices[segments * 3];

    for (int i = 0; i < segments; i++) {
        float angle = 2.0f * std::numbers::pi * i / segments;
        circle_vertices[i * 3] = 0.8f * cos(angle);
        circle_vertices[i * 3 + 1] = 0.8f * sin(angle);
        circle_vertices[i * 3 + 2] = 0.0f;
    }

    glGenVertexArrays(1, &data.vao_circle);
    glGenBuffers(1, &data.vbo_circle);

    glBindVertexArray(data.vao_circle);
    glBindBuffer(GL_ARRAY_BUFFER, data.vbo_circle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(circle_vertices), circle_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    data.circle_vertex_count = segments;

    // create hand (rectangle)
    float hand_vertices[] = {-0.02f, 0.0f, 0.0f, 0.02f, 0.0f, 0.0f, 0.02f, 0.7f, 0.0f, -0.02f, 0.7f, 0.0f};

    // create tick mark (rectangle at edge of circle)
    float tick_vertices[] = {-0.02f, 0.65f, 0.0f, 0.02f, 0.65f, 0.0f, 0.02f, 0.80f, 0.0f, -0.02f, 0.80f, 0.0f};

    glGenVertexArrays(1, &data.vao_hand);
    glGenBuffers(1, &data.vbo_hand);

    glBindVertexArray(data.vao_hand);
    glBindBuffer(GL_ARRAY_BUFFER, data.vbo_hand);
    glBufferData(GL_ARRAY_BUFFER, sizeof(hand_vertices), hand_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    // create tick marks vao
    glGenVertexArrays(1, &data.vao_tick);
    glGenBuffers(1, &data.vbo_tick);

    glBindVertexArray(data.vao_tick);
    glBindBuffer(GL_ARRAY_BUFFER, data.vbo_tick);
    glBufferData(GL_ARRAY_BUFFER, sizeof(tick_vertices), tick_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return data;
}

GLuint create_shader_program() {
    GLuint vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex_shader, 1, &vertex_shader_text, NULL);
    glCompileShader(vertex_shader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertex_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex_shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment_shader, 1, &fragment_shader_text, NULL);
    glCompileShader(fragment_shader);

    glGetShaderiv(fragment_shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment_shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);

    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader_program, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    return shader_program;
}

int main() {
    Window window{200, 200, "tbx_clock"};
    window.move_center_of_window_to_normalized(0, 0);

    // set callback to enforce square window (doesn't work right now)
    glfwSetFramebufferSizeCallback(window.glfw_window, framebuffer_size_callback);
    glfwSetWindowAspectRatio(window.glfw_window, 1, 1);

    ClockData clock_data = prepare_clock_data();
    GLuint shader_program = create_shader_program();

    GLint transform_loc = glGetUniformLocation(shader_program, "transform");
    GLint color_loc = glGetUniformLocation(shader_program, "color");

    int width, height;

    while (!glfwWindowShouldClose(window.glfw_window)) {
        glfwGetFramebufferSize(window.glfw_window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shader_program);

        time_t now = time(0);
        tm *ltm = localtime(&now);

        float seconds = ltm->tm_sec;
        float minutes = ltm->tm_min + seconds / 60.0f;
        float hours = (ltm->tm_hour % 12) + minutes / 60.0f;

        float second_angle = -(seconds / 60.0f) * 2.0f * std::numbers::pi;
        float minute_angle = -(minutes / 60.0f) * 2.0f * std::numbers::pi;
        float hour_angle = -(hours / 12.0f) * 2.0f * std::numbers::pi;

        float identity[16];
        create_identity_matrix(identity);

        // draw clock circle
        glUniform3f(color_loc, 0.8f, 0.8f, 0.8f);
        glUniformMatrix4fv(transform_loc, 1, GL_FALSE, identity);
        glBindVertexArray(clock_data.vao_circle);
        glDrawArrays(GL_LINE_LOOP, 0, clock_data.circle_vertex_count);

        // draw hour marks
        for (int i = 0; i < 12; i++) {
            float angle = -(i / 12.0f) * 2.0f * std::numbers::pi;
            float mat[16], rot[16];
            create_rotation_matrix(angle, rot);

            glUniform3f(color_loc, 0.9f, 0.9f, 0.9f);
            glUniformMatrix4fv(transform_loc, 1, GL_FALSE, rot);
            glBindVertexArray(clock_data.vao_tick);
            glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        }

        // draw hour hand
        float hour_mat[16], hour_rot[16], hour_scale[16];
        create_rotation_matrix(hour_angle, hour_rot);
        create_scale_matrix(1.0f, 0.5f, hour_scale);
        multiply_matrices(hour_scale, hour_rot, hour_mat);

        glUniform3f(color_loc, 1.0f, 1.0f, 1.0f);
        glUniformMatrix4fv(transform_loc, 1, GL_FALSE, hour_mat);
        glBindVertexArray(clock_data.vao_hand);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        // draw minute hand
        float minute_mat[16], minute_rot[16], minute_scale[16];
        create_rotation_matrix(minute_angle, minute_rot);
        create_scale_matrix(0.7f, 0.75f, minute_scale);
        multiply_matrices(minute_scale, minute_rot, minute_mat);

        glUniform3f(color_loc, 0.7f, 0.9f, 1.0f);
        glUniformMatrix4fv(transform_loc, 1, GL_FALSE, minute_mat);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        // draw second hand
        float second_mat[16], second_rot[16], second_scale[16];
        create_rotation_matrix(second_angle, second_rot);
        create_scale_matrix(0.4f, 0.85f, second_scale);
        multiply_matrices(second_scale, second_rot, second_mat);

        glUniform3f(color_loc, 1.0f, 0.3f, 0.3f);
        glUniformMatrix4fv(transform_loc, 1, GL_FALSE, second_mat);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

        glfwSwapBuffers(window.glfw_window);
        glfwPollEvents();

        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }

    glfwDestroyWindow(window.glfw_window);

    glDeleteVertexArrays(1, &clock_data.vao_circle);
    glDeleteBuffers(1, &clock_data.vbo_circle);
    glDeleteVertexArrays(1, &clock_data.vao_hand);
    glDeleteBuffers(1, &clock_data.vbo_hand);
    glDeleteVertexArrays(1, &clock_data.vao_tick);
    glDeleteBuffers(1, &clock_data.vbo_tick);
    glDeleteProgram(shader_program);

    glfwTerminate();
    exit(EXIT_SUCCESS);
}
