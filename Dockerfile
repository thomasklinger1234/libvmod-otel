ARG VARNISH_VERSION=9.1.0

FROM varnish:${VARNISH_VERSION}

USER root

RUN apt-get update -y; \
    apt-get install -y \
        autoconf \
        automake \
        autoconf-archive \
        build-essential \
        git \
        libtool \
        m4 \
        pkg-config \
        python3-docutils \
        python3-sphinx \
        varnish-dev 
