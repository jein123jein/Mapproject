<template>
  <div id="app">
    <MapCanvas />
  </div>
</template>

<script>
import MapCanvas from './components/MapCanvas.vue';

export default {
  components: {
    MapCanvas,
  },
};
</script>

<style>
body, html, #app {
  height: 100%;
  margin: 0;
  padding: 0;
}
</style>
