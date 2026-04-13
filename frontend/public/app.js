let startPoint = null;
    let endPoint = null;
    let polylineLayer = null; // 用于保存当前的路径
    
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
  
        // 发送请求获取路径
        const queryParams = new URLSearchParams({
          start_lat: startPoint[0],
          start_lon: startPoint[1],
          end_lat: endPoint[0],
          end_lon: endPoint[1],
          mode: mode
        });
  
        axios.get(`http://localho.st:18080/shortest_path?${queryParams.toString()}`)
        .then(response => {
          const path = response.data;

          // 如果已经有路径存在，先移除原来的路径
          if (polylineLayer) {
            map.removeLayer(polylineLayer);
          }

          // 用于存储所有生成的多段线
          const polylines = [];

          // 遍历路径数据，并根据颜色分段绘制
          for (let i = 0; i < path.length - 1; i++) {
            const start = path[i];
            const end = path[i + 1];

            // 使用每段路径的颜色绘制
            const polyline = L.polyline([[start.lat, start.lon], [end.lat, end.lon]], {
              color: start.color,
              weight: 4, // 设置线宽
              opacity: 0.8 // 设置透明度
            }).addTo(map);

            polylines.push(polyline);
          }

          // 将所有路径加入到同一个图层组
          polylineLayer = L.layerGroup(polylines).addTo(map);

          // 调整地图视图到路径范围
          const bounds = L.featureGroup(polylines).getBounds();
          map.fitBounds(bounds);
        })
        .catch(error => {
          console.error('路径查询失败', error);
        });

    //     axios.get(`http://localho.st:18080/shortest_path?${queryParams.toString()}`)
    //     .then(response => {
    //         const path = response.data.path;
    
    //         // 确保 path 是一个数组
    //         if (!Array.isArray(path)) {
    //             throw new Error('Invalid path data');
    //         }
    
    //         // 如果已经有路径存在，先移除原来的路径
    //         if (polylineLayer) {
    //             map.removeLayer(polylineLayer);
    //         }
    
    //         // 用于存储所有生成的多段线
    //         const polylines = [];
    
    //         // 遍历路径数据，并根据颜色分段绘制
    //         for (let i = 0; i < path.length - 1; i++) {
    //             const start = path[i];
    //             const end = path[i + 1];
    
    //             // 使用每段路径的颜色绘制
    //             const polyline = L.polyline([[start.lat, start.lon], [end.lat, end.lon]], {
    //                 color: start.color,
    //                 weight: 4, // 设置线宽
    //                 opacity: 0.8 // 设置透明度
    //             }).addTo(map);
    
    //             polylines.push(polyline);
    //         }
    
    //         // 将所有路径加入到同一个图层组
    //         if (polylines.length > 0) {
    //             polylineLayer = L.layerGroup(polylines).addTo(map);
    
    //             // 调整地图视图到路径范围
    //             const bounds = L.featureGroup(polylines).getBounds();
    //             map.fitBounds(bounds);
    //         } else {
    //             throw new Error('No valid polylines to display');
    //         }
    
    //         // 生成路线说明
    //         const routeDescription = document.getElementById('routeDescription');
    //         routeDescription.innerHTML = ''; // 清空之前的说明
    //         let description = '';
    //         let currentMode = '';
    //         let currentLine = '';
    //         let currentDistance = 0;
    //         const colorToLine = {
    //             "#E4002B": "1号线",
    //             "#2CD5C4": "16号线",
    //             "#BBA786": "15号线",
    //             "#827a04": "14号线",
    //             "#d6a461": "18号线",
    //             "#AC4FC6": "5号线",
    //             "#97D700": "2号线",
    //             "#FFD100": "3号线",
    //             "#5F259F": "4号线",
    //             "#D9017A": "6号线",
    //             "#FF6900": "7号线",
    //             "#009FDF": "8号线",
    //             "#71C5E8": "9号线",
    //             "#C1A7E2": "10号线",
    //             "#76232F": "11号线",
    //             "#007B5F": "12号线",
    //             "#EF95CF": "13号线",
    //             "#C09C83": "17号线"
    //         };
    
    //         path.forEach((point, index) => {
    //             if (index < path.length - 1) {
    //                 const nextPoint = path[index + 1];
    //                 const distance = haversine(point.lat, point.lon, nextPoint.lat, nextPoint.lon);
    
    //                 if (point.color !== currentMode) {
    //                     if (currentMode !== '') {
    //                         description += `沿${currentLine} ${currentMode} ${currentDistance.toFixed(2)}公里，`;
    //                     }
    //                     currentMode = point.color;
    //                     currentLine = point.name;
    //                     currentDistance = distance;
    //                     if (mode === "subway" && colorToLine[currentMode]) {
    //                         description += `到达${point.name}站，乘坐${colorToLine[currentMode]}，`;
    //                     } else {
    //                         description += `沿${currentLine} ${currentMode} ${currentDistance.toFixed(2)}公里，`;
    //                     }
    //                 } else {
    //                     currentDistance += distance;
    //                 }
    //             }
    //         });
    
    //         description += `到达目的地。`;
    //         routeDescription.innerText = description;
    //     })
    //     .catch(error => {
    //         console.error('路径查询失败', error);
    //     });
    
    // function haversine(lat1, lon1, lat2, lon2) {
    //     const R = 6371; // 地球半径，单位：公里
    //     const dLat = (lat2 - lat1) * Math.PI / 180;
    //     const dLon = (lon2 - lon1) * Math.PI / 180;
    //     const a = Math.sin(dLat / 2) * Math.sin(dLat / 2) +
    //               Math.cos(lat1 * Math.PI / 180) * Math.cos(lat2 * Math.PI / 180) *
    //               Math.sin(dLon / 2) * Math.sin(dLon / 2);
    //     const c = 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
    //     return R * c;
    // }
      });
  
      // 点击>>图标时重新显示控制面板
      document.getElementById('toggleControls').addEventListener('click', () => {
        document.getElementById('controls').classList.toggle('hidden');
      });
    });