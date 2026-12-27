# LUSH

Lush represents the local user shell

To Install: ./autogen.sh && ./configure --prefix=/usr && make && sudo make install
To Run: demo
To Uninstall: sudo make uninstall

## Krad Radio

Build dependencies on Ubuntu 24.04:

    sudo apt install build-essential autoconf automake libtool pkg-config \
      libopus-dev libvorbis-dev libflac-dev libtheora-dev libvpx-dev libx264-dev \
      libfdk-aac-dev libmp3lame-dev libsamplerate0-dev libcairo2-dev \
      libfreetype-dev libavformat-dev libavcodec-dev libavdevice-dev \
      libavfilter-dev libswscale-dev libssl-dev libturbojpeg0-dev libgif-dev \
      libasound2-dev libjack-jackd2-dev libudev-dev libxkbcommon-dev \
      libwayland-dev libx11-xcb-dev libxcb-image0-dev libxcb-shm0-dev \
      libxcb-util-dev libbitstream-dev libcap-dev uuid-dev

Run a station with the web rack at http://localhost:8080/rack/index.html:

    KRAD_WEB_ROOT=$PWD/web/rack KRAD_WEB_PORT=8080 daemon/krad_radio mystation

It uses JACK for audio. On a PipeWire desktop put `pw-jack` in front of the
command. The web port listens on all interfaces and has no login.
