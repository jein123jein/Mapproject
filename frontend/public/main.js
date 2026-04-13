let startPoint = null;
let endPoint = null;
let polylineLayer = null; // 用于保存当前的路径
let nameMarkers = []; // 用于保存名称标记
let currentPath = []; // 用于保存当前的路径数据

// 初始化地图
var map = L.map('map').setView([31.2304, 121.4737], 13);
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
  attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
}).addTo(map);

// 自定义图标
var customIcon = L.icon({
  iconUrl: 'https://unpkg.com/leaflet@1.7.1/dist/images/marker-icon.png',
  iconSize: [25, 41],
  iconAnchor: [12, 41]
});

// 高德地址提示功能
const autoCompleteStart = new AMap.AutoComplete({ input: 'start' });
const autoCompleteEnd = new AMap.AutoComplete({ input: 'end' });

// 高德地理编码插件
AMap.plugin('AMap.Geocoder', function() {
  const geocoder = new AMap.Geocoder({ city: '全国' });

  // 地址转坐标函数
  function getLatLng(address, callback) {
    geocoder.getLocation(address, function(status, result) {
      if (status === 'complete' && result.info === 'OK') {
        const location = result.geocodes[0].location;
        callback([location.lat, location.lng]); // 返回 [纬度, 经度]
      } else {
        alert('地址解析失败: ' + address);
      }
    });
  }

  // 查找起点地址
  document.getElementById('searchStart').addEventListener('click', () => {
    const startAddress = document.getElementById('start').value;
    if (!startAddress) {
      alert('请输入起点地址');
      return;
    }

    getLatLng(startAddress, (startCoords) => {
      startPoint = startCoords;
      L.marker(startPoint, { icon: customIcon }).addTo(map).bindPopup('起点').openPopup();
      map.setView(startPoint, 13);
    });
  });

  // 查找终点地址
  document.getElementById('searchEnd').addEventListener('click', () => {
    const endAddress = document.getElementById('end').value;
    if (!endAddress) {
      alert('请输入终点地址');
      return;
    }

    getLatLng(endAddress, (endCoords) => {
      endPoint = endCoords;
      L.marker(endPoint, { icon: customIcon }).addTo(map).bindPopup('终点').openPopup();
      map.setView(endPoint, 13);
    });
  });

  document.getElementById('route').addEventListener('click', () => {
    if (!startPoint || !endPoint) {
      alert('请先输入起点和终点地址');
      return;
    }

    // 隐藏控制面板并显示图标
    document.getElementById('controls').classList.add('hidden');

    const mode = document.getElementById('mode').value; // 获取出行方式
    const algorithm = document.getElementById('algorithm').value; // 获取算法选择

    // 发送请求获取路径
    const queryParams = new URLSearchParams({
      start_lat: startPoint[0],
      start_lon: startPoint[1],
      end_lat: endPoint[0],
      end_lon: endPoint[1],
      mode: mode,
      algorithm: algorithm
    });

    axios.get(`http://localho.st:18080/shortest_path?${queryParams.toString()}`)
      .then(response => {
          const path = response.data.path;
          currentPath = path; // 保存当前路径数据

          // 如果已经有路径存在，先移除原来的路径
          if (polylineLayer) {
              map.removeLayer(polylineLayer);
          }
          // 移除之前的名称标记
          nameMarkers.forEach(marker => map.removeLayer(marker));
          nameMarkers = [];

          // 用于存储所有生成的多段线
          const polylines = [];

          // 遍历路径数据，并根据颜色分段绘制
          for (let i = 0; i < path.length - 1; i++) {
              const start = path[i];
              const end = path[i + 1];

              // 使用每段路径的颜色绘制
              const polyline = L.polyline([[start.lat, start.lon], [end.lat, end.lon]], {
                  color: start.color,
                  weight: 7, // 设置线宽
                  opacity: 0.8 // 设置透明度
              }).addTo(map);

              polylines.push(polyline);
          }

          // 将所有路径加入到同一个图层组
          if (polylines.length > 0) {
              polylineLayer = L.layerGroup(polylines).addTo(map);

              // 调整地图视图到路径范围
              const bounds = L.featureGroup(polylines).getBounds();
              map.fitBounds(bounds);
          } else {
              throw new Error('No valid polylines to display');
          }
      })
      .catch(error => {
          console.error('路径查询失败', error);
      });
  });

  // 点击>>图标时重新显示控制面板
  document.getElementById('toggleControls').addEventListener('click', () => {
    document.getElementById('controls').classList.toggle('hidden');
  });

  // 显示路线名称
  document.getElementById('showRouteDetails').addEventListener('click', () => {
    const namePositions = {}; // 用于存储每条路的中间位置

    // 计算每条路的中间位置
    for (let i = 0; i < currentPath.length - 1; i++) {
        const start = currentPath[i];
        const end = currentPath[i + 1];

        if (start.name && (!namePositions[start.name] || namePositions[start.name].count < i)) {
            namePositions[start.name] = {
                lat: (start.lat + end.lat) / 2,
                lon: (start.lon + end.lon) / 2,
                count: i
            };
        }
    }

    // 添加起点名称标记
    if (currentPath.length > 0 && currentPath[0].name) {
        const start = currentPath[0];
        const marker = L.marker([start.lat, start.lon], {
            icon: L.divIcon({
                className: 'name-label',
                html: `<div>${start.name}</div>`
            })
        }).addTo(map);
        nameMarkers.push(marker);
    }

    // 添加名称标记
    for (const name in namePositions) {
        const pos = namePositions[name];
        const marker = L.marker([pos.lat, pos.lon], {
            icon: L.divIcon({
                className: 'name-label',
                html: `<div>${name}</div>`
            })
        }).addTo(map);
        nameMarkers.push(marker);
    }
  });

  // 隐藏路线名称
  document.getElementById('hideRouteDetails').addEventListener('click', () => {
    nameMarkers.forEach(marker => map.removeLayer(marker));
    nameMarkers = [];
  });

  // 动态调整标记的缩放比例
  map.on('zoomend', () => {
    nameMarkers.forEach(marker => marker.addTo(map));
  });
});

let selectedPoints = [];
let polygonLayer = null;

document.getElementById('selectPoints').addEventListener('click', () => {
  map.on('click', onMapClick);
});

document.getElementById('drawPolygon').addEventListener('click', () => {
  if (selectedPoints.length < 3) {
    alert('请至少选择三个点');
    return;
  }

  if (polygonLayer) {
    map.removeLayer(polygonLayer);
  }

  polygonLayer = L.polygon(selectedPoints, {
    color: 'red',
    fillColor: 'red',
    fillOpacity: 0.5
  }).addTo(map);

  // 将多边形顶点坐标转换为查询参数
  const queryParams = new URLSearchParams();
  selectedPoints.forEach((point, index) => {
    queryParams.append(`points[${index}][lat]`, point[0]);
    queryParams.append(`points[${index}][lon]`, point[1]);
  });

  // 发送多边形顶点坐标到后端
  axios.get(`http://localho.st:18080/api/polygon?${queryParams.toString()}`)
    .then(response => {
      console.log('多边形顶点坐标已发送到后端');
    })
    .catch(error => {
      console.error('发送多边形顶点坐标失败', error);
    });

  // 清空选点
  selectedPoints = [];
  map.off('click', onMapClick);
});

function onMapClick(e) {
  selectedPoints.push([e.latlng.lat, e.latlng.lng]);
  L.marker(e.latlng).addTo(map);
}