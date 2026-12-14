#pragma once

#include <string>


namespace kerf {

/**
 * @brief Interface for contexts, the connection to the GPU that draws to a window
 * 
 */
class AbstractContext {
public:
    AbstractContext() = default;
    virtual ~AbstractContext() = default;

    AbstractContext(AbstractContext& other) = delete;
    AbstractContext& operator=(AbstractContext& context) = delete;
    AbstractContext(const AbstractContext&& other) = delete;
    AbstractContext& operator=(const AbstractContext&& context) = delete;

    // ------------------------------------------------
    // Functions
    // ------------------------------------------------

    /**
     * @brief draws go to the window's back buffer until a target is bound
     * 
     */
    virtual void bindBackBuffer() = 0;

    /**
     * @brief ends the frame and shows the back buffer
     * the engine only knows a front and a back buffer, a backend may keep more
     * contexts of headless windows end the frame without showing it
     * 
     */
    virtual void swapBuffers() = 0;

    /**
     * @brief waits until the GPU is done with everything drawn so far
     * 
     */
    virtual void finish() = 0;

    /**
     * @brief throws if the graphics API reported errors since the last check
     * 
     * @param where put in the message, such as "in scenePass"
     */
    virtual void checkErrors(const std::string& where) = 0;
};

} // namespace kerf
