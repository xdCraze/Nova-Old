/*
 * MIT License
 *
 * Copyright (c) 2021-2023 webview
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE

 * SOFTWARE.
 */

#ifndef WEBVIEW_H
#define WEBVIEW_H

 // ====================================================================
 //
 // START OF library/include/webview/def.h
 //
 // ====================================================================

#ifndef WEBVIEW_DEF_H
#define WEBVIEW_DEF_H

#ifdef WEBVIEW_STATIC
#define WEBVIEW_API static
#else
#ifdef _WIN32
#ifdef WEBVIEW_BUILD
#define WEBVIEW_API __declspec(dllexport)
#else
#define WEBVIEW_API __declspec(dllimport)
#endif
#else
#if __GNUC__ >= 4
#define WEBVIEW_API __attribute__((visibility("default")))
#else
#define WEBVIEW_API
#endif
#endif
#endif

#endif /* WEBVIEW_DEF_H */
// ====================================================================
//
// END OF library/include/webview/def.h
//
// ====================================================================

// ====================================================================
//
// START OF library/include/webview/lib.h
//
// ====================================================================

#ifndef WEBVIEW_LIB_H
#define WEBVIEW_LIB_H


#ifdef __cplusplus
extern "C" {
#endif

    /**
     * @brief Opaque handle to a webview instance.
     *
     * A webview instance is used to create and manage a webview window.
     */
    typedef void* webview_t;

    /**
     * @brief Creates a new webview instance.
     *
     * @param debug If set to true, the developer tools will be enabled.
     * @param window A pointer to a native window handle. If it is null, a new
     * window will be created.
     * @return A new webview instance.
     */
    WEBVIEW_API webview_t webview_create(int debug, void* window);

    /**
     * @brief Destroys a webview instance and closes the window.
     *
     * @param w The webview instance to destroy.
     */
    WEBVIEW_API void webview_destroy(webview_t w);

    /**
     * @brief Runs the webview event loop.
     *
     * This function is blocking. It will not return until the webview window is
     * closed.
     *
     * @param w The webview instance to run.
     */
    WEBVIEW_API void webview_run(webview_t w);

    /**
     * @brief Terminates the webview event loop.
     *
     * This function is non-blocking. It will cause `webview_run` to return.
     *
     * @param w The webview instance to terminate.
     */
    WEBVIEW_API void webview_terminate(webview_t w);

    /**
     * @brief Dispatches a function to be executed on the main thread.
     *
     * This function is useful for calling webview functions from other threads.
     *
     * @param w The webview instance.
     * @param fn The function to be executed.
     * @param arg A pointer to an argument to be passed to the function.
     */
    WEBVIEW_API void webview_dispatch(webview_t w, void (*fn)(webview_t w, void* arg),
        void* arg);

    /**
     * @brief Gets a native window handle.
     *
     * @param w The webview instance.
     * @return A native window handle.
     */
    WEBVIEW_API void* webview_get_window(webview_t w);

    /**
     * @brief Sets the title of the webview window.
     *
     * @param w The webview instance.
     * @param title The new title.
     */
    WEBVIEW_API void webview_set_title(webview_t w, const char* title);

    /**
     * @brief Hints for the size of the webview window.
     */
    typedef enum {
        WEBVIEW_HINT_NONE,  ///< Width and height are default size
        WEBVIEW_HINT_MIN,   ///< Width and height are minimum bounds
        WEBVIEW_HINT_MAX,   ///< Width and height are maximum bounds
        WEBVIEW_HINT_FIXED, ///< Window size can not be changed by a user
    } webview_hint_t;

    /**
     * @brief Sets the size of the webview window.
     *
     * @param w The webview instance.
     * @param width The new width.
     * @param height The new height.
     * @param hints The hints for the size.
     */
    WEBVIEW_API void webview_set_size(webview_t w, int width, int height,
        webview_hint_t hints);

    /**
     * @brief Navigates the webview to a new URL.
     *
     * @param w The webview instance.
     * @param url The new URL.
     */
    WEBVIEW_API void webview_navigate(webview_t w, const char* url);

    /**
     * @brief Sets the HTML content of the webview.
     *
     * @param w The webview instance.
     * @param html The new HTML content.
     */
    WEBVIEW_API void webview_set_html(webview_t w, const char* html);

    /**
     * @brief Injects JavaScript code to be executed on the webview.
     *
     * @param w The webview instance.
     * @param js The JavaScript code to be executed.
     */
    WEBVIEW_API void webview_init(webview_t w, const char* js);

    /**
     * @brief Evaluates JavaScript code on the webview.
     *
     * @param w The webview instance.
     * @param js The JavaScript code to be evaluated.
     */
    WEBVIEW_API void webview_eval(webview_t w, const char* js);

    /**
     * @brief Binds a C function to be called from JavaScript.
     *
     * @param w The webview instance.
     * @param name The name of the function to be called from JavaScript.
     * @param fn The C function to be called.
     * @param arg A pointer to an argument to be passed to the function.
     */
    WEBVIEW_API void webview_bind(webview_t w, const char* name,
        void (*fn)(const char* seq, const char* req,
            void* arg),
        void* arg);

    /**
     * @brief Unbinds a C function previously bound with `webview_bind`.
     *
     * @param w The webview instance.
     * @param name The name of the function to unbind.
     */
    WEBVIEW_API void webview_unbind(webview_t w, const char* name);

    /**
     * @brief Returns a value from a C function to JavaScript.
     *
     * @param w The webview instance.
     * @param seq The sequence number of the call.
     * @param status The status of the call.
     * @param result The result of the call.
     */
    WEBVIEW_API void webview_return(webview_t w, const char* seq, int status,
        const char* result);

#ifdef __cplusplus
}
#endif

#endif /* WEBVIEW_LIB_H */
// ====================================================================
//
// END OF library/include/webview/lib.h
//
// ====================================================================


// ====================================================================
//
// START OF library/src/c_api_impl.hh
//
// ====================================================================

#ifndef WEBVIEW_C_API_IMPL_HH
#define WEBVIEW_C_API_IMPL_HH

#include <memory>
#include <utility>


// ====================================================================
//
// START OF library/include/webview/webview.h
//
// ====================================================================

#ifndef WEBVIEW_CXX_H
#define WEBVIEW_CXX_H

#include <functional>
#include <string>
#include <unordered_map>


namespace webview {

    class webview;

    using dispatch_fn_t = std::function<void(webview&)>;
    using binding_fn_t = std::function<void(std::string, std::string, void*)>;

    /**
     * @brief The C++ wrapper for the webview library.
     *
     * This class is a C++ wrapper for the webview library. It provides a more
     * convenient API for C++ developers.
     */
    class webview {
    public:
        /**
         * @brief Creates a new webview instance.
         *
         * @param debug If set to true, the developer tools will be enabled.
         * @param window A pointer to a native window handle. If it is null, a new
         * window will be created.
         */
        webview(bool debug = false, void* window = nullptr);

        ~webview();

        /**
         * @brief Runs the webview event loop.
         *
         * This function is blocking. It will not return until the webview window is
         * closed.
         */
        void run();

        /**
         * @brief Terminates the webview event loop.
         *
         * This function is non-blocking. It will cause `run` to return.
         */
        void terminate();

        /**
         * @brief Dispatches a function to be executed on the main thread.
         *
         * This function is useful for calling webview functions from other threads.
         *
         * @param f The function to be executed.
         */
        void dispatch(dispatch_fn_t f);

        /**
         * @brief Gets a native window handle.
         *
         * @return A native window handle.
         */
        void* window();

        /**
         * @brief Sets the title of the webview window.
         *
         * @param title The new title.
         */
        void set_title(const std::string& title);

        /**
         * @brief Sets the size of the webview window.
         *
         * @param width The new width.
         * @param height The new height.
         * @param hints The hints for the size.
         */
        void set_size(int width, int height, webview_hint_t hints);

        /**
         * @brief Navigates the webview to a new URL.
         *
         * @param url The new URL.
         */
        void navigate(const std::string& url);

        /**
         * @brief Sets the HTML content of the webview.
         *
         * @param html The new HTML content.
         */
        void set_html(const std::string& html);

        /**
         * @brief Injects JavaScript code to be executed on the webview.
         *
         * @param js The JavaScript code to be executed.
         */
        void init(const std::string& js);

        /**
         * @brief Evaluates JavaScript code on the webview.
         *
         * @param js The JavaScript code to be evaluated.
         */
        void eval(const std::string& js);

        /**
         * @brief Binds a C++ function to be called from JavaScript.
         *
         * @param name The name of the function to be called from JavaScript.
         * @param fn The C++ function to be called.
         * @param arg A pointer to an argument to be passed to the function.
         */
        void bind(const std::string& name, binding_fn_t fn, void* arg = nullptr);

        /**
         * @brief Binds a C++ function with a return value to be called from
         * JavaScript.
         *
         * The C++ function is expected to have the following signature:
         * `std::string(std::string)`.
         *
         * @param name The name of the function to be called from JavaScript.
         * @param fn The C++ function to be called.
         */
        template <typename F>
        void bind(const std::string& name, F fn) {
            static_assert(
                std::is_invocable_r_v<std::string, F, std::string>,
                "callback must be a std::function<std::string(std::string)>");
            bind(
                name,
                [this, fn](std::string seq, std::string req, void*) {
                    return_value(seq, 0, fn(req));
                },
                nullptr);
        }

        /**
         * @brief Unbinds a C++ function previously bound with `bind`.
         *
         * @param name The name of the function to unbind.
         */
        void unbind(const std::string& name);

    private:
        /**
         * @brief Returns a value from a C++ function to JavaScript.
         *
         * @param seq The sequence number of the call.
         * @param status The status of the call.
         * @param result The result of the.
         */
        void return_value(const std::string& seq, int status,
            const std::string& result);

        webview_t m_webview;
    };

} /* namespace webview */

#endif /* WEBVIEW_CXX_H */
// ====================================================================
//
// END OF library/include/webview/webview.h
//
// ====================================================================


webview_t webview_create(int debug, void* window) {
    return new webview::webview(debug, window);
}

void webview_destroy(webview_t w) {
    delete static_cast<webview::webview*>(w);
}

void webview_run(webview_t w) {
    static_cast<webview::webview*>(w)->run();
}

void webview_terminate(webview_t w) {
    static_cast<webview::webview*>(w)->terminate();
}

void webview_dispatch(webview_t w, void (*fn)(webview_t w, void* arg),
    void* arg) {
    static_cast<webview::webview*>(w)->dispatch(
        [=](webview::webview& wv) { fn(&wv, arg); });
}

void* webview_get_window(webview_t w) {
    return static_cast<webview::webview*>(w)->window();
}

void webview_set_title(webview_t w, const char* title) {
    static_cast<webview::webview*>(w)->set_title(title);
}

void webview_set_size(webview_t w, int width, int height,
    webview_hint_t hints) {
    static_cast<webview::webview*>(w)->set_size(width, height, hints);
}

void webview_navigate(webview_t w, const char* url) {
    static_cast<webview::webview*>(w)->navigate(url);
}

void webview_set_html(webview_t w, const char* html) {
    static_cast<webview::webview*>(w)->set_html(html);
}

void webview_init(webview_t w, const char* js) {
    static_cast<webview::webview*>(w)->init(js);
}

void webview_eval(webview_t w, const char* js) {
    static_cast<webview::webview*>(w)->eval(js);
}

void webview_bind(webview_t w, const char* name,
    void (*fn)(const char* seq, const char* req, void* arg),
    void* arg) {
    static_cast<webview::webview*>(w)->bind(
        name,
        [=](std::string seq, std::string req, void*) {
            fn(seq.c_str(), req.c_str(), arg);
        },
        arg);
}

void webview_unbind(webview_t w, const char* name) {
    static_cast<webview::webview*>(w)->unbind(name);
}

void webview_return(webview_t w, const char* seq, int status,
    const char* result) {
    static_cast<webview::webview*>(w)->return_value(seq, status, result);
}

#endif /* WEBVIEW_C_API_IMPL_HH */
// ====================================================================
//
// END OF library/src/c_api_impl.hh
//
// ====================================================================

// ====================================================================
//
// START OF platform/common.h
//
// ====================================================================

#ifndef WEBVIEW_PLATFORM_COMMON_H
#define WEBVIEW_PLATFORM_COMMON_H

#include <string>

namespace webview {
    namespace detail {

        // TODO: Use a C++-style cast.
#define WEBVIEW_DELEGATE_INVOKE(w, name, ...)                                  \
  (w)->m_##name##_cb((w), __VA_ARGS__)

        inline const std::string url_encode(const std::string& s) {
            std::string encoded;
            for (auto c : s) {
                if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
                    encoded += c;
                }
                else {
                    encoded += '%';
                    char hex[3];
                    sprintf(hex, "%02X", (unsigned char)c);
                    encoded += hex;
                }
            }
            return encoded;
        }

        inline const std::string url_decode(const std::string& s) {
            std::string decoded;
            for (unsigned int i = 0; i < s.length(); i++) {
                if (s[i] == '%') {
                    int v;
                    sscanf(s.substr(i + 1, 2).c_str(), "%x", &v);
                    decoded += (char)v;
                    i += 2;
                }
                else if (s[i] == '+') {
                    decoded += ' ';
                }
                else {
                    decoded += s[i];
                }
            }
            return decoded;
        }

        inline const std::string json_escape(const std::string& s) {
            std::string escaped;
            for (auto c : s) {
                switch (c) {
                case '"':
                    escaped += "\\\"";
                    break;
                case '\\':
                    escaped += "\\\\";
                    break;
                case '\b':
                    escaped += "\\b";
                    break;
                case '\f':
                    escaped += "\\f";
                    break;
                case '\n':
                    escaped += "\\n";
                    break;
                case '\r':
                    escaped += "\\r";
                    break;
                case '\t':
                    escaped += "\\t";
                    break;
                default:
                    escaped += c;
                    break;
                }
            }
            return escaped;
        }

    } /* namespace detail */
} /* namespace webview */

#endif /* WEBVIEW_PLATFORM_COMMON_H */
// ====================================================================
//
// END OF platform/common.h
//
// ====================================================================

// ====================================================================
//
// START OF platform/platform.h
//
// ====================================================================

#ifndef WEBVIEW_PLATFORM_PLATFORM_H
#define WEBVIEW_PLATFORM_PLATFORM_H

#include <atomic>
#include <future>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace webview {
    namespace detail {

        class platform_webview {
        public:
            virtual ~platform_webview() = default;

            virtual void run() = 0;
            virtual void terminate() = 0;
            virtual void dispatch(dispatch_fn_t f) = 0;
            virtual void set_title(const std::string& title) = 0;
            virtual void set_size(int width, int height, webview_hint_t hints) = 0;
            virtual void navigate(const std::string& url) = 0;
            virtual void set_html(const std::string& html) = 0;
            virtual void init(const std::string& js) = 0;
            virtual void eval(const std::string& js) = 0;
        };

    } /* namespace detail */
} /* namespace webview */

#endif /* WEBVIEW_PLATFORM_PLATFORM_H */
// ====================================================================
//
// END OF platform/platform.h
//
// ====================================================================


#if defined(_WIN32)
// ====================================================================
//
// START OF platform/win32.h
//
// ====================================================================

#ifndef WEBVIEW_PLATFORM_WIN32_H
#define WEBVIEW_PLATFORM_WIN32_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <string>
#include <system_error>


// ====================================================================
//
// START OF platform/win32/webview2.h
//
// ====================================================================

#ifndef WEBVIEW_PLATFORM_WIN32_WEBVIEW2_H
#define WEBVIEW_PLATFORM_WIN32_WEBVIEW2_H

#include <wrl.h>

// ====================================================================
//
// START OF vendor/WebView2.h
//
// ====================================================================

#ifndef __webview2_h__
#define __webview2_h__

#include <ole2.h>
#include <wrl/client.h>
#include <string>

#ifndef __core_webview2_h__
#include "CoreWebView2.h"
#endif

#endif // __webview2_h__
// = an empty file that just includes CoreWebView2.h
// ====================================================================
//
// END OF vendor/WebView2.h
//
// ====================================================================


#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Web.UI.Interop.h>

namespace webview {
    namespace detail {

        using namespace Microsoft::WRL;
        using namespace winrt;
        using namespace Windows::Foundation;
        using namespace Windows::Web::UI;
        using namespace Windows::Web::UI::Interop;

        class webview2 : public platform_webview {
        public:
            webview2(bool debug, void* window,
                std::unordered_map<std::string, binding_fn_t>& bindings,
                void* arg);

            ~webview2() override;
            void run() override;
            void terminate() override;
            void dispatch(dispatch_fn_t f) override;
            void* window();
            void set_title(const std::string& title) override;
            void set_size(int width, int height, webview_hint_t hints) override;
            void navigate(const std::string& url) override;
            void set_html(const std::string& html) override;
            void init(const std::string& js) override;
            void eval(const std::string& js) override;
            void return_value(const std::string& seq, int status,
                const std::string& result);

        private:
            HRESULT on_message(LPCWSTR message);

            HRESULT on_nav_starting(ICoreWebView2* sender,
                ICoreWebView2NavigationStartingEventArgs* args);

            HRESULT on_nav_completed(ICoreWebView2* sender,
                ICoreWebView2NavigationCompletedEventArgs* args);

            HRESULT create_webview_controller(HWND hwnd);

            HWND m_window = nullptr;
            POINT m_min_size = { 0, 0 };
            POINT m_max_size = { 0, 0 };
            DWORD m_main_thread = GetCurrentThreadId();
            std::atomic_flag m_is_running;

            WebViewControl m_webview = nullptr;
            WebViewControlProcess m_process = nullptr;
            ICoreWebView2Controller* m_controller = nullptr;
            ICoreWebView2* m_webview2 = nullptr;

            std::unordered_map<std::string, binding_fn_t>& m_bindings;
            void* m_arg;

            bool m_debug;
        };

    } /* namespace detail */
} /* namespace webview */

#endif /* WEBVIEW_PLATFORM_WIN32_WEBVIEW2_H */
// ====================================================================
//
// END OF platform/win32/webview2.h
//
// ====================================================================


namespace webview {
    namespace detail {

        class win32_webview : public platform_webview {
        public:
            win32_webview(bool debug, void* window,
                std::unordered_map<std::string, binding_fn_t>& bindings,
                void* arg);

            void run() override;
            void terminate() override;
            void dispatch(dispatch_fn_t f) override;
            void* window();
            void set_title(const std::string& title) override;
            void set_size(int width, int height, webview_hint_t hints) override;
            void navigate(const std::string& url) override;
            void set_html(const std::string& html) override;
            void init(const std::string& js) override;
            void eval(const std::string& js) override;
            void return_value(const std::string& seq, int status,
                const std::string& result);

        private:
            webview2 m_webview2;
        };

    } /* namespace detail */
} /* namespace webview */

#endif /* WEBVIEW_PLATFORM_WIN32_H */
// ====================================================================
//
// END OF platform/win32.h
//
// ====================================================================

#endif

#ifdef __cplusplus
#include <string>


namespace webview {
    webview::webview(bool debug, void* window) {
        m_webview = new detail::win32_webview(debug, window, m_bindings, this);
    }
    webview::~webview() {
        delete static_cast<detail::win32_webview*>(m_webview);
    }
    void webview::run() {
        static_cast<detail::win32_webview*>(m_webview)->run();
    }
    void webview::terminate() {
        static_cast<detail::win32_webview*>(m_webview)->terminate();
    }
    void webview::dispatch(dispatch_fn_t f) {
        static_cast<detail::win32_webview*>(m_webview)->dispatch(f);
    }
    void* webview::window() {
        return static_cast<detail::win32_webview*>(m_webview)->window();
    }
    void webview::set_title(const std::string& title) {
        static_cast<detail::win32_webview*>(m_webview)->set_title(title);
    }
    void webview::set_size(int width, int height, webview_hint_t hints) {
        static_cast<detail::win32_webview*>(m_webview)->set_size(width, height,
            hints);
    }
    void webview::navigate(const std::string& url) {
        static_cast<detail::win32_webview*>(m_webview)->navigate(url);
    }
    void webview::set_html(const std::string& html) {
        static_cast<detail::win32_webview*>(m_webview)->set_html(html);
    }
    void webview::init(const std::string& js) {
        static_cast<detail::win32_webview*>(m_webview)->init(js);
    }
    void webview::eval(const std::string& js) {
        static_cast<detail::win32_webview*>(m_webview)->eval(js);
    }
    void webview::bind(const std::string& name, binding_fn_t fn, void* arg) {
        m_bindings[name] = fn;
    }
    void webview::unbind(const std::string& name) { m_bindings.erase(name); }
    void webview::return_value(const std::string& seq, int status,
        const std::string& result) {
        static_cast<detail::win32_webview*>(m_webview)->return_value(seq, status,
            result);
    }
} // namespace webview
#endif /* __cplusplus */

#if defined(_WIN32)
// ====================================================================
//
// START OF platform/win32/win32.cc
//
// ====================================================================

#include <codecvt>
#include <string>


namespace webview {
    namespace detail {

        win32_webview::win32_webview(
            bool debug, void* window,
            std::unordered_map<std::string, binding_fn_t>& bindings, void* arg)
            : m_webview2(debug, window, bindings, arg) {
        }

        void win32_webview::run() { m_webview2.run(); }

        void win32_webview::terminate() { m_webview2.terminate(); }

        void win32_webview::dispatch(dispatch_fn_t f) { m_webview2.dispatch(f); }

        void* win32_webview::window() { return m_webview2.window(); }

        void win32_webview::set_title(const std::string& title) {
            m_webview2.set_title(title);
        }

        void win32_webview::set_size(int width, int height, webview_hint_t hints) {
            m_webview2.set_size(width, height, hints);
        }

        void win32_webview::navigate(const std::string& url) { m_webview2.navigate(url); }

        void win32_webview::set_html(const std::string& html) { m_webview2.set_html(html); }

        void win32_webview::init(const std::string& js) { m_webview2.init(js); }

        void win32_webview::eval(const std::string& js) { m_webview2.eval(js); }

        void win32_webview::return_value(const std::string& seq, int status,
            const std::string& result) {
            m_webview2.return_value(seq, status, result);
        }

    } /* namespace detail */
} /* namespace webview */
// ====================================================================
//
// END OF platform/win32/win32.cc
//
// ====================================================================

// ====================================================================
//
// START OF platform/win32/webview2.cc
//
// ====================================================================

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <WebView2.h>


// A holder for a function that needs to be executed on the main thread.
struct dispatch_arg {
    webview::detail::dispatch_fn_t f;
    webview::webview& w;
};

// A holder for a function that needs to be executed on the main thread.
struct eval_arg {
    std::string js;
    webview::detail::webview2* w;
};

namespace webview {
    namespace detail {

        static const WCHAR* WEBVIEW_WINDOW_CLASS_NAME = L"WebView";
        static const WCHAR* WEBVIEW_DISPATCH_MESSAGE_NAME =
            L"WebViewDispatch";

        // Converts a narrow string to a wide string.
        static inline std::wstring to_wstring(const std::string& s) {
            if (s.empty()) {
                return L"";
            }
            int len =
                MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.length(), NULL, 0);
            std::wstring ws(len, 0);
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.length(), &ws[0], len);
            return ws;
        }

        // Converts a wide string to a narrow string.
        static inline std::string to_string(const std::wstring& ws) {
            if (ws.empty()) {
                return "";
            }
            int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.length(), NULL,
                0, NULL, NULL);
            std::string s(len, 0);
            WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), (int)ws.length(), &s[0], len,
                NULL, NULL);
            return s;
        }

        // Message handler for the webview window.
        static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
            auto w = (webview2*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
            if (w) {
                switch (msg) {
                case WM_SIZE:
                    w->set_size(LOWORD(lp), HIWORD(lp), WEBVIEW_HINT_NONE);
                    break;
                case WM_CLOSE:
                    DestroyWindow(hwnd);
                    break;
                case WM_DESTROY:
                    w->terminate();
                    break;
                default:
                    UINT dispatch_msg = RegisterWindowMessageW(WEBVIEW_DISPATCH_MESSAGE_NAME);
                    if (msg == dispatch_msg) {
                        auto arg = (dispatch_arg*)lp;
                        arg->f(arg->w);
                        delete arg;
                    }
                    else {
                        return DefWindowProc(hwnd, msg, wp, lp);
                    }
                }
            }
            else {
                return DefWindowProc(hwnd, msg, wp, lp);
            }
            return 0;
        }

        webview2::webview2(bool debug, void* window,
            std::unordered_map<std::string, binding_fn_t>& bindings,
            void* arg)
            : m_bindings(bindings), m_arg(arg), m_debug(debug) {
            if (window) {
                m_window = (HWND)window;
            }
            else {
                // Register the window class.
                WNDCLASSEXW wc;
                ZeroMemory(&wc, sizeof(WNDCLASSEXW));
                wc.cbSize = sizeof(WNDCLASSEXW);
                wc.style = CS_HREDRAW | CS_VREDRAW;
                wc.lpfnWndProc = wnd_proc;
                wc.hInstance = GetModuleHandle(nullptr);
                wc.lpszClassName = WEBVIEW_WINDOW_CLASS_NAME;
                RegisterClassExW(&wc);

                // Create the window.
                m_window = CreateWindowW(WEBVIEW_WINDOW_CLASS_NAME, L"",
                    WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                    640, 480, nullptr, nullptr, GetModuleHandle(nullptr),
                    nullptr);
            }

            // Set the user data to a pointer to this class.
            SetWindowLongPtr(m_window, GWLP_USERDATA, (LONG_PTR)this);

            // Show the window.
            ShowWindow(m_window, SW_SHOW);
            UpdateWindow(m_window);
            SetFocus(m_window);

            // Create the webview controller.
            auto cb =
                Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                    [this](HRESULT result,
                        ICoreWebView2Environment* env) -> HRESULT {
                            if (FAILED(result)) {
                                return result;
                            }
                            auto r = env->CreateCoreWebView2Controller(m_window,
                                Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                                    [this](HRESULT result,
                                        ICoreWebView2Controller* controller) -> HRESULT {
                                            if (FAILED(result)) {
                                                return result;
                                            }
                                            m_controller = controller;
                                            m_controller->get_CoreWebView2(&m_webview2);
                                            m_webview2->AddRef();
                                            m_controller->AddRef();

                                            // Add a script to the webview that will notify the host of
                                            // any messages.
                                            m_webview2->add_WebMessageReceived(
                                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                                    [this](ICoreWebView2* sender,
                                                        ICoreWebView2WebMessageReceivedEventArgs
                                                        * args) -> HRESULT {
                                                            LPWSTR message;
                                                            args->get_WebMessageAsString(&message);
                                                            on_message(message);
                                                            CoTaskMemFree(message);
                                                            return S_OK;
                                                    })
                                                .Get(),
                                                nullptr);

                                            m_webview2->add_NavigationStarting(
                                                Callback<ICoreWebView2NavigationStartingEventHandler>(
                                                    [this](
                                                        ICoreWebView2* sender,
                                                        ICoreWebView2NavigationStartingEventArgs
                                                        * args) -> HRESULT {
                                                            on_nav_starting(sender, args);
                                                            return S_OK;
                                                    })
                                                .Get(),
                                                nullptr);

                                            m_webview2->add_NavigationCompleted(
                                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                                    [this](
                                                        ICoreWebView2* sender,
                                                        ICoreWebView2NavigationCompletedEventArgs
                                                        * args) -> HRESULT {
                                                            on_nav_completed(sender, args);
                                                            return S_OK;
                                                    })
                                                .Get(),
                                                nullptr);

                                            create_webview_controller(m_window);
                                            return S_OK;
                                    })
                                .Get());
                            if (FAILED(r)) {
                                return r;
                            }
                            return S_OK;
                    });
            auto r = CreateCoreWebView2EnvironmentWithOptions(nullptr, nullptr, nullptr,
                cb.Get());
            if (FAILED(r)) {
                throw std::system_error(r, std::system_category(),
                    "failed to create webview2 environment");
            }
        }

        webview2::~webview2() {
            if (m_controller) {
                m_controller->Close();
                m_controller->Release();
            }
            if (m_webview2) {
                m_webview2->Release();
            }
        }

        void webview2::run() {
            m_is_running.test_and_set();
            MSG msg;
            while (m_is_running.test_and_set() && GetMessage(&msg, NULL, 0, 0)) {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }

        void webview2::terminate() { m_is_running.clear(); }

        void webview2::dispatch(dispatch_fn_t f) {
            UINT dispatch_msg = RegisterWindowMessageW(WEBVIEW_DISPATCH_MESSAGE_NAME);
            auto arg = new dispatch_arg{ f, *(webview*)m_arg };
            PostThreadMessage(m_main_thread, dispatch_msg, 0, (LPARAM)arg);
        }

        void* webview2::window() { return m_window; }

        void webview2::set_title(const std::string& title) {
            SetWindowTextW(m_window, to_wstring(title).c_str());
        }

        void webview2::set_size(int width, int height, webview_hint_t hints) {
            if (m_controller == nullptr) {
                return;
            }
            RECT r;
            GetClientRect(m_window, &r);
            r.right = r.left + width;
            r.bottom = r.top + height;
            if (hints == WEBVIEW_HINT_FIXED) {
                DWORD style = GetWindowLong(m_window, GWL_STYLE);
                style &= ~WS_THICKFRAME;
                SetWindowLong(m_window, GWL_STYLE, style);
            }
            AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
            SetWindowPos(m_window, NULL, r.left, r.top, r.right - r.left,
                r.bottom - r.top,
                SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE | SWP_FRAMECHANGED);
            m_controller->put_Bounds(r);
        }

        void webview2::navigate(const std::string& url) {
            auto ws = to_wstring(url);
            m_webview2->Navigate(ws.c_str());
        }

        void webview2::set_html(const std::string& html) {
            auto ws = to_wstring(html);
            m_webview2->NavigateToString(ws.c_str());
        }

        void webview2::init(const std::string& js) {
            auto ws = to_wstring(js);
            m_webview2->AddScriptToExecuteOnDocumentCreated(ws.c_str(), nullptr);
        }

        void webview2::eval(const std::string& js) {
            auto ws = to_wstring(js);
            m_webview2->ExecuteScript(ws.c_str(), nullptr);
        }

        void webview2::return_value(const std::string& seq, int status,
            const std::string& result) {
            eval("window.external.resolve(" + seq + ", " + std::to_string(status) +
                ", " + result + ")");
        }

        HRESULT webview2::on_message(LPCWSTR message) {
            std::string s = to_string(message);
            auto seq = s.substr(0, s.find(','));
            s = s.substr(s.find(',') + 1);
            auto name = s.substr(0, s.find(','));
            s = s.substr(s.find(',') + 1);
            auto args = s;
            auto it = m_bindings.find(name);
            if (it != m_bindings.end()) {
                it->second(seq, args, m_arg);
            }
            return S_OK;
        }

        HRESULT webview2::on_nav_starting(
            ICoreWebView2* sender, ICoreWebView2NavigationStartingEventArgs* args) {
            return S_OK;
        }

        HRESULT webview2::on_nav_completed(
            ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) {
            return S_OK;
        }

        HRESULT webview2::create_webview_controller(HWND hwnd) {
            RECT r;
            GetClientRect(hwnd, &r);
            m_controller->put_Bounds(r);
            return S_OK;
        }

    } /* namespace detail */
} /* namespace webview */

#endif /* _WIN32 */
// ====================================================================
//
// END OF platform/win32/webview2.cc
//
// ====================================================================

#endif /* WEBVIEW_H */