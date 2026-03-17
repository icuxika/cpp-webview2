<script setup lang="ts">
import { onMounted, onUnmounted } from "vue";

const test = async () => {
  window.chrome.webview.postMessage(`window.document.URL是: ${window.document.URL}`);
};
const listener: WebView2EventListenerOrEventListenerObject = (event: Event & { data?: any }) => {
  console.log("来自C++: ", event.data);
};
onMounted(() => {
  window.chrome.webview.addEventListener("message", listener);
});
onUnmounted(() => {
  window.chrome.webview.removeEventListener("message", listener);
});
</script>

<template>
  <div class="about">
    <h1>This is an about page</h1>
    <button type="button" @click="test">test</button>
  </div>
</template>

<style>
@media (min-width: 1024px) {
  .about {
    min-height: 100vh;
    display: flex;
    align-items: center;
  }
}
</style>
