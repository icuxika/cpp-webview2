declare global {
  interface WebView2EventListener {
    (evt: Event & { data?: any }): void
  }

  interface WebView2EventListenerObject {
    handleEvent(object: Event & { data?: any }): void
  }

  type WebView2EventListenerOrEventListenerObject =
    | WebView2EventListener
    | WebView2EventListenerObject

  interface Webview {
    addEventListener(
      type: string,
      listener: WebView2EventListenerOrEventListenerObject,
      options?: boolean | AddEventListenerOptions,
    ): void

    removeEventListener(
      type: string,
      listener: WebView2EventListenerOrEventListenerObject,
      options?: boolean | EventListenerOptions,
    ): void

    postMessage(message: any): void

    postMessageWithAdditionalObjects(message: any, additionalObjects: ArrayLike<any>): void

    releaseBuffer(buffer: ArrayBuffer): void
  }

  interface Window {
    chrome: {
      webview: Webview
    }
  }
}

export {}
