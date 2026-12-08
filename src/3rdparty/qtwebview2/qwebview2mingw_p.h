// NOTE MinGW: Its WRL has no Callback, GCC ignores the MIDL_INTERFACE uuids and Qt defines
//             Q_ASSERT_SUCCEEDED for MSVC only, so we provide them for this plugin.

#ifndef QWEBVIEW2MINGW_P_H
#define QWEBVIEW2MINGW_P_H

#include <atomic>
#include <utility>

#define Q_ASSERT_SUCCEEDED(hr) \
    Q_ASSERT_X(SUCCEEDED(hr), Q_FUNC_INFO, qPrintable(qt_error_string(hr)));

__CRT_UUID_DECL(ICoreWebView2_2,
                0x9e8f0cf8, 0xe670, 0x4b5e, 0xb2, 0xbc, 0x73, 0xe0, 0x61, 0xe3, 0x18, 0x4c)
__CRT_UUID_DECL(ICoreWebView2_22,
                0xdb75dfc7, 0xa857, 0x4632, 0xa3, 0x98, 0x69, 0x69, 0xdd, 0xe2, 0x6c, 0x0a)
__CRT_UUID_DECL(ICoreWebView2Settings2,
                0xee9a0f68, 0xf46c, 0x4e32, 0xac, 0x23, 0xef, 0x8c, 0xac, 0x22, 0x4d, 0x2a)
__CRT_UUID_DECL(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,
                0x4e8a3389, 0xc9d8, 0x4bd2, 0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d)
__CRT_UUID_DECL(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
                0x6c4819f3, 0xc9b7, 0x4260, 0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c)
__CRT_UUID_DECL(ICoreWebView2NavigationStartingEventHandler,
                0x9adbe429, 0xf36d, 0x432b, 0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3)
__CRT_UUID_DECL(ICoreWebView2NavigationCompletedEventHandler,
                0xd33a35bf, 0x1c49, 0x4f98, 0x93, 0xab, 0x00, 0x6e, 0x05, 0x33, 0xfe, 0x1c)
__CRT_UUID_DECL(ICoreWebView2WebResourceRequestedEventHandler,
                0xab00b74c, 0x15f1, 0x4646, 0x80, 0xe8, 0xe7, 0x63, 0x41, 0xd2, 0x5d, 0x71)
__CRT_UUID_DECL(ICoreWebView2ContentLoadingEventHandler,
                0x364471e7, 0xf2be, 0x4910, 0xbd, 0xba, 0xd7, 0x20, 0x77, 0xd5, 0x1c, 0x4b)
__CRT_UUID_DECL(ICoreWebView2NewWindowRequestedEventHandler,
                0xd4c185fe, 0xc81c, 0x4989, 0x97, 0xaf, 0x2d, 0x3f, 0xa7, 0xab, 0x56, 0x51)
__CRT_UUID_DECL(ICoreWebView2GetCookiesCompletedHandler,
                0x5a4f5069, 0x5c15, 0x47c3, 0x86, 0x46, 0xf4, 0xde, 0x1c, 0x11, 0x66, 0x70)
__CRT_UUID_DECL(ICoreWebView2ExecuteScriptCompletedHandler,
                0x49511172, 0xcc67, 0x4bca, 0x99, 0x23, 0x13, 0x71, 0x12, 0xf4, 0xc4, 0xcc)

namespace Microsoft {
namespace WRL {

template <typename I, typename F, typename M = decltype(&I::Invoke)>
class CallbackImpl;

template <typename I, typename F, typename... A>
class CallbackImpl<I, F, HRESULT (STDMETHODCALLTYPE I::*)(A...)> final : public I
{
public:
    CallbackImpl(F function) : count(1), function(std::move(function)) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void ** object) override
    {
        if (id != __uuidof(IUnknown) && id != __uuidof(I))
        {
            *object = nullptr;

            return E_NOINTERFACE;
        }

        *object = this;

        AddRef();

        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++count; }

    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG result = --count;

        if (result == 0) delete this;

        return result;
    }

    HRESULT STDMETHODCALLTYPE Invoke(A... arguments) override { return function(arguments...); }

private:
    std::atomic<ULONG> count;

    F function;
};

template <typename I, typename F>
ComPtr<I> Callback(F function)
{
    ComPtr<I> result;

    result.Attach(new CallbackImpl<I, F>(std::move(function)));

    return result;
}

}
}

#endif // QWEBVIEW2MINGW_P_H
